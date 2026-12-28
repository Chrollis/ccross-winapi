<script setup lang="ts">
import { computed, nextTick, onBeforeUnmount, onMounted, reactive, ref, watch } from "vue";

import type { CrosshairState } from "../crosshair";
import type { TargetWindow } from "../targets";

type ViewPreset = "fit" | "actual" | "custom";

const props = defineProps<{
  state: CrosshairState;
  target: TargetWindow;
  targets: TargetWindow[];
}>();

const emit = defineEmits<{
  "update:target": [value: TargetWindow];
  refresh: [];
}>();

const previewSurface = ref<HTMLDivElement | null>(null);
const previewSvg = ref<SVGSVGElement | null>(null);
const targetBlock = ref<HTMLDivElement | null>(null);
const svgSize = reactive({ width: 272, height: 153 });
const dpr = ref(window.devicePixelRatio || 1);
const view = reactive({
  scale: 1 / dpr.value,
  x: 0,
  y: 0,
  preset: "actual" as ViewPreset,
});

const menuOpen = ref(false);
const search = ref("");
const refreshSpinning = ref(false);
const dragging = ref(false);
let lastPointerX = 0;
let lastPointerY = 0;
let resizeObserver: ResizeObserver | undefined;
let refreshTimer: number | undefined;

const filteredTargets = computed(() => {
  const query = search.value.trim().toLowerCase();
  if (!query) return props.targets;
  return props.targets.filter((item) =>
    `${item.title} ${item.process} ${item.pid}`.toLowerCase().includes(query),
  );
});

const fitScale = () => Math.min(svgSize.width / props.target.width, svgSize.height / props.target.height);
const maxScale = () => 8 / dpr.value;

function clampView() {
  const viewWidth = svgSize.width / view.scale;
  const viewHeight = svgSize.height / view.scale;
  if (viewWidth >= props.target.width) {
    view.x = (props.target.width - viewWidth) / 2;
  } else {
    view.x = Math.min(Math.max(view.x, 0), props.target.width - viewWidth);
  }
  if (viewHeight >= props.target.height) {
    view.y = (props.target.height - viewHeight) / 2;
  } else {
    view.y = Math.min(Math.max(view.y, 0), props.target.height - viewHeight);
  }
}

function applyFit() {
  view.scale = fitScale();
  view.x = (props.target.width - svgSize.width / view.scale) / 2;
  view.y = (props.target.height - svgSize.height / view.scale) / 2;
  view.preset = "fit";
}

function applyActual() {
  view.scale = 1 / dpr.value;
  view.x = (props.target.width - svgSize.width / view.scale) / 2;
  view.y = (props.target.height - svgSize.height / view.scale) / 2;
  view.preset = "actual";
}

function zoomAt(nextScale: number, cssX: number, cssY: number) {
  const scale = Math.min(maxScale(), Math.max(fitScale(), nextScale));
  if (Math.abs(scale - view.scale) < 0.0001) return;
  const targetX = view.x + cssX / view.scale;
  const targetY = view.y + cssY / view.scale;
  view.scale = scale;
  view.x = targetX - cssX / scale;
  view.y = targetY - cssY / scale;
  view.preset = "custom";
  clampView();
}

function syncSize() {
  if (!previewSvg.value) return;
  svgSize.width = previewSvg.value.clientWidth || 272;
  svgSize.height = previewSvg.value.clientHeight || 153;
  dpr.value = window.devicePixelRatio || 1;
  if (view.preset === "fit") {
    applyFit();
  } else if (view.preset === "actual") {
    applyActual();
  } else {
    clampView();
  }
}

function onPointerDown(event: PointerEvent) {
  if (event.button !== 0 || !previewSurface.value) return;
  dragging.value = true;
  lastPointerX = event.clientX;
  lastPointerY = event.clientY;
  previewSurface.value.setPointerCapture(event.pointerId);
}

function onPointerMove(event: PointerEvent) {
  if (!dragging.value) return;
  const dx = event.clientX - lastPointerX;
  const dy = event.clientY - lastPointerY;
  lastPointerX = event.clientX;
  lastPointerY = event.clientY;
  const previousX = view.x;
  const previousY = view.y;
  view.x -= dx / view.scale;
  view.y -= dy / view.scale;
  clampView();
  if (Math.abs(view.x - previousX) > 0.001 || Math.abs(view.y - previousY) > 0.001) {
    view.preset = "custom";
  }
}

function endDrag(event: PointerEvent) {
  if (!dragging.value) return;
  dragging.value = false;
  if (previewSurface.value?.hasPointerCapture(event.pointerId)) {
    previewSurface.value.releasePointerCapture(event.pointerId);
  }
}

function onWheel(event: WheelEvent) {
  if (!previewSurface.value) return;
  const rect = previewSurface.value.getBoundingClientRect();
  const factor = Math.exp(-event.deltaY * 0.0015);
  zoomAt(view.scale * factor, event.clientX - rect.left, event.clientY - rect.top);
}

function chooseTarget(target: TargetWindow) {
  emit("update:target", target);
  menuOpen.value = false;
  search.value = "";
}

function refreshTargets() {
  emit("refresh");
  refreshSpinning.value = false;
  window.clearTimeout(refreshTimer);
  nextTick(() => {
    refreshSpinning.value = true;
    refreshTimer = window.setTimeout(() => {
      refreshSpinning.value = false;
    }, 500);
  });
}

function onDocumentClick(event: MouseEvent) {
  if (!targetBlock.value?.contains(event.target as Node)) menuOpen.value = false;
}

const percent = computed(() => Math.round(view.scale * dpr.value * 100));
const viewBox = computed(
  () => `${view.x} ${view.y} ${svgSize.width / view.scale} ${svgSize.height / view.scale}`,
);
const crossX = computed(() => props.target.width / 2 + props.state.offsetX);
const crossY = computed(() => props.target.height / 2 + props.state.offsetY);
const scaledImageWidth = computed(
  () => (props.state.image.width * props.state.image.scaleX) / 100,
);
const scaledImageHeight = computed(
  () => (props.state.image.height * props.state.image.scaleY) / 100,
);
const imageVisible = computed(
  () =>
    props.state.crossEnabled &&
    props.state.image.dataUrl.length > 0 &&
    props.state.image.width > 0 &&
    props.state.image.height > 0 &&
    scaledImageWidth.value > 0 &&
    scaledImageHeight.value > 0,
);
const imageX = computed(
  () => props.target.width / 2 + props.state.image.x - scaledImageWidth.value / 2,
);
const imageY = computed(
  () => props.target.height / 2 + props.state.image.y - scaledImageHeight.value / 2,
);
const armsTransform = computed(
  () => `rotate(${-props.state.angle} ${crossX.value} ${crossY.value})`,
);
const armRects = computed(() => {
  const arms = props.state.arms;
  const thickness = arms.thickness;
  const length = Math.max(0, arms.length - arms.gap);
  return {
    right: {
      x: crossX.value + arms.gap,
      y: crossY.value - thickness / 2,
      width: length,
      height: thickness,
    },
    left: {
      x: crossX.value - arms.length,
      y: crossY.value - thickness / 2,
      width: length,
      height: thickness,
    },
    up: {
      x: crossX.value - thickness / 2,
      y: crossY.value - arms.length,
      width: thickness,
      height: length,
    },
    down: {
      x: crossX.value - thickness / 2,
      y: crossY.value + arms.gap,
      width: thickness,
      height: length,
    },
  };
});

watch(
  () => props.target,
  () =>
    nextTick(() => {
      syncSize();
      if (view.preset === "actual") applyActual();
      else applyFit();
    }),
);

onMounted(() => {
  document.addEventListener("click", onDocumentClick);
  window.addEventListener("resize", syncSize);
  if ("ResizeObserver" in window && previewSvg.value) {
    resizeObserver = new ResizeObserver(syncSize);
    resizeObserver.observe(previewSvg.value);
  }
  nextTick(() => {
    syncSize();
    applyActual();
  });
});

onBeforeUnmount(() => {
  document.removeEventListener("click", onDocumentClick);
  window.removeEventListener("resize", syncSize);
  resizeObserver?.disconnect();
  window.clearTimeout(refreshTimer);
});
</script>

<template>
  <aside class="sidebar">
    <div class="sidebar-header">
      <span class="sidebar-title">Preview</span>
      <span class="live-label"><span class="live-dot"></span>Live</span>
    </div>

    <div
      ref="previewSurface"
      class="preview-surface"
      :class="{ dragging }"
      :style="{ aspectRatio: `${target.width} / ${target.height}` }"
      title="Drag to pan, wheel to zoom"
      @pointerdown="onPointerDown"
      @pointermove="onPointerMove"
      @pointerup="endDrag"
      @pointercancel="endDrag"
      @wheel.prevent="onWheel"
    >
      <svg ref="previewSvg" :viewBox="viewBox" aria-label="Overlay preview">
        <image
          v-if="imageVisible"
          :href="state.image.dataUrl"
          :x="imageX"
          :y="imageY"
          :width="scaledImageWidth"
          :height="scaledImageHeight"
        ></image>
        <g
          v-if="state.crossEnabled && state.arms.enabled"
          :transform="armsTransform"
        >
          <rect
            v-if="state.arms.right"
            :x="armRects.right.x"
            :y="armRects.right.y"
            :width="armRects.right.width"
            :height="armRects.right.height"
            :fill="state.arms.color"
          ></rect>
          <rect
            v-if="state.arms.left"
            :x="armRects.left.x"
            :y="armRects.left.y"
            :width="armRects.left.width"
            :height="armRects.left.height"
            :fill="state.arms.color"
          ></rect>
          <rect
            v-if="state.arms.up"
            :x="armRects.up.x"
            :y="armRects.up.y"
            :width="armRects.up.width"
            :height="armRects.up.height"
            :fill="state.arms.color"
          ></rect>
          <rect
            v-if="state.arms.down"
            :x="armRects.down.x"
            :y="armRects.down.y"
            :width="armRects.down.width"
            :height="armRects.down.height"
            :fill="state.arms.color"
          ></rect>
        </g>
        <circle
          v-if="state.crossEnabled && state.inner.enabled"
          :cx="crossX"
          :cy="crossY"
          :r="state.inner.radius"
          :stroke="state.inner.color"
          :stroke-width="state.inner.thickness"
          fill="none"
        ></circle>
        <circle
          v-if="state.crossEnabled && state.outer.enabled"
          :cx="crossX"
          :cy="crossY"
          :r="state.outer.radius"
          :stroke="state.outer.color"
          :stroke-width="state.outer.thickness"
          fill="none"
        ></circle>
      </svg>
    </div>

    <div class="preview-controls">
      <span class="scale-label">{{ percent }}%</span>
      <div class="scale-switch" aria-label="Preview scale">
        <button
          class="scale-button"
          :class="{ active: view.preset === 'fit' }"
          type="button"
          @click="applyFit"
        >
          Fit
        </button>
        <button
          class="scale-button"
          :class="{ active: view.preset === 'actual' }"
          type="button"
          @click="applyActual"
        >
          1:1
        </button>
      </div>
    </div>

    <div ref="targetBlock" class="target-block">
      <div class="field-heading">
        <label>Target window</label>
        <button
          class="icon-button"
          type="button"
          aria-label="Refresh target windows"
          @click="refreshTargets"
        >
          <svg
            :class="{ spin: refreshSpinning }"
            viewBox="0 0 20 20"
            fill="none"
            stroke="currentColor"
            stroke-width="1.5"
          >
            <path d="M16.2 8A6.5 6.5 0 1 0 16 12.3"></path>
            <path d="M16.5 4.5V8H13"></path>
          </svg>
        </button>
      </div>

      <button
        class="combo-button"
        :class="{ open: menuOpen }"
        type="button"
        :aria-expanded="menuOpen"
        @click="menuOpen = !menuOpen"
      >
        <span class="app-glyph" :style="{ background: target.color }">{{ target.glyph }}</span>
        <span class="combo-copy"><strong>{{ target.title }}</strong></span>
        <svg viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width="1.5" aria-hidden="true">
          <path d="m4 6 4 4 4-4"></path>
        </svg>
      </button>

      <div v-if="menuOpen" class="combo-menu">
        <input
          v-model="search"
          class="combo-search"
          type="text"
          placeholder="Search windows"
        />
        <div class="target-list">
          <button
            v-for="candidate in filteredTargets"
            :key="candidate.id"
            class="target-option"
            :class="{ active: candidate.id === target.id }"
            type="button"
            @click="chooseTarget(candidate)"
          >
            <span class="app-glyph" :style="{ background: candidate.color }">
              {{ candidate.glyph }}
            </span>
            <span class="option-copy">
              <strong>{{ candidate.title }}</strong>
              <small>
                {{ candidate.process
                }}{{ candidate.pid ? ` · PID ${candidate.pid}` : "" }}
              </small>
            </span>
          </button>
        </div>
      </div>
    </div>

    <div class="sidebar-details">
      <div class="detail-row">
        <span>Tracking</span>
            <strong class="foreground-state">
              {{ state.crossEnabled && target.id ? "Foreground" : "Paused" }}
            </strong>
      </div>
      <div class="detail-row">
        <span>Target client</span>
        <strong>{{ target.width }} × {{ target.height }}</strong>
      </div>
      <div class="detail-row">
        <span>Preview</span>
        <strong>{{ percent }}%</strong>
      </div>
    </div>
  </aside>
</template>
