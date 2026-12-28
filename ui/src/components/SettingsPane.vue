<script setup lang="ts">
import { ref } from "vue";

import type { CrosshairState, PresetName } from "../crosshair";
import RangeNumber from "./RangeNumber.vue";

type TabName = "crosshair" | "rings" | "arms" | "image";

const props = defineProps<{
  state: CrosshairState;
  preset: PresetName;
  revision: number;
}>();

const emit = defineEmits<{
  "update:preset": [value: PresetName];
  browse: [];
  clear: [];
}>();

const model = props.state;
const lockAspect = ref(true);
const activeTab = ref<TabName>("crosshair");
const tabs: { id: TabName; label: string }[] = [
  { id: "crosshair", label: "Crosshair" },
  { id: "rings", label: "Rings" },
  { id: "arms", label: "Arms" },
  { id: "image", label: "Image" },
];

function formatColor(color: string) {
  return `${color}ff`.toUpperCase();
}

function onPresetChange(event: Event) {
  emit("update:preset", (event.target as HTMLSelectElement).value as PresetName);
}

function updateImageScale(axis: "x" | "y", value: number) {
  if (lockAspect.value) {
    model.image.scaleX = value;
    model.image.scaleY = value;
  } else if (axis === "x") {
    model.image.scaleX = value;
  } else {
    model.image.scaleY = value;
  }
}
</script>

<template>
  <main class="content">
    <div class="content-header">
      <div>
        <h1>Crosshair settings</h1>
        <p>Overlay layout and appearance for the selected target.</p>
      </div>
      <div class="preset-field">
        <label for="presetSelect">Preset</label>
        <div class="select-wrap">
          <select
            id="presetSelect"
            class="preset-select"
            :value="preset"
            @change="onPresetChange"
          >
            <option value="default">Default</option>
            <option value="dot">Precision Dot</option>
            <option value="cross">Open Cross</option>
          </select>
        </div>
      </div>
    </div>

    <div class="tabs" role="tablist">
      <button
        v-for="tab in tabs"
        :key="tab.id"
        class="tab"
        :class="{ active: activeTab === tab.id }"
        type="button"
        @click="activeTab = tab.id"
      >
        {{ tab.label }}
      </button>
    </div>

    <div class="tab-scroll">
      <section v-show="activeTab === 'crosshair'" class="tab-panel active">
        <div class="group">
          <h2 class="group-title">General</h2>
          <div class="setting-row">
            <div class="setting-copy">
              <label for="crossEnabled">Enable crosshair</label>
              <small>Show the overlay while the selected target is active.</small>
            </div>
            <div class="setting-control">
              <label class="switch">
                <input id="crossEnabled" v-model="model.crossEnabled" type="checkbox" />
                <span class="switch-track"></span>
              </label>
            </div>
          </div>
        </div>

        <div class="group">
          <h2 class="group-title">Position</h2>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Horizontal offset</label>
              <small>Pixels from the center of the target client area.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                v-model="model.offsetX"
                :soft-max="128"
                :soft-min="-128"
                :expand="64"
                symmetric
                :revision="revision"
              />
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Vertical offset</label>
              <small>Pixels from the center of the target client area.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                v-model="model.offsetY"
                :soft-max="128"
                :soft-min="-128"
                :expand="64"
                symmetric
                :revision="revision"
              />
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Rotation</label>
              <small>Rotation applied to the four arm directions.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                v-model="model.angle"
                :min="-180"
                :max="180"
                :soft-max="180"
                :expand="180"
                symmetric
                :revision="revision"
              />
            </div>
          </div>
        </div>
      </section>

      <section v-show="activeTab === 'rings'" class="tab-panel active">
        <div class="group">
          <h2 class="group-title">Inner ring</h2>
          <div class="setting-row">
            <div class="setting-copy">
              <label for="innerEnabled">Enable inner ring</label>
            </div>
            <div class="setting-control">
              <label class="switch">
                <input id="innerEnabled" v-model="model.inner.enabled" type="checkbox" />
                <span class="switch-track"></span>
              </label>
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Radius</label>
              <small>Pixels.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                v-model="model.inner.radius"
                :min="0"
                :soft-max="64"
                :soft-min="0"
                :expand="32"
                :revision="revision"
              />
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Thickness</label>
              <small>Pixels.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                v-model="model.inner.thickness"
                :min="1"
                :soft-max="16"
                :soft-min="1"
                :expand="8"
                :revision="revision"
              />
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy"><span class="label">Color</span></div>
            <div class="setting-control">
              <div class="color-control">
                <label class="color-well">
                  <input v-model="model.inner.color" type="color" />
                </label>
                <span class="hex-value">{{ formatColor(model.inner.color) }}</span>
              </div>
            </div>
          </div>
        </div>

        <div class="group">
          <h2 class="group-title">Outer ring</h2>
          <div class="setting-row">
            <div class="setting-copy">
              <label for="outerEnabled">Enable outer ring</label>
            </div>
            <div class="setting-control">
              <label class="switch">
                <input id="outerEnabled" v-model="model.outer.enabled" type="checkbox" />
                <span class="switch-track"></span>
              </label>
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Radius</label>
              <small>Pixels.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                v-model="model.outer.radius"
                :min="0"
                :soft-max="128"
                :soft-min="0"
                :expand="64"
                :revision="revision"
              />
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Thickness</label>
              <small>Pixels.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                v-model="model.outer.thickness"
                :min="1"
                :soft-max="16"
                :soft-min="1"
                :expand="8"
                :revision="revision"
              />
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy"><span class="label">Color</span></div>
            <div class="setting-control">
              <div class="color-control">
                <label class="color-well">
                  <input v-model="model.outer.color" type="color" />
                </label>
                <span class="hex-value">{{ formatColor(model.outer.color) }}</span>
              </div>
            </div>
          </div>
        </div>
      </section>

      <section v-show="activeTab === 'arms'" class="tab-panel active">
        <div class="group">
          <h2 class="group-title">Arms</h2>
          <div class="setting-row">
            <div class="setting-copy">
              <label for="armsEnabled">Enable arms</label>
            </div>
            <div class="setting-control">
              <label class="switch">
                <input id="armsEnabled" v-model="model.arms.enabled" type="checkbox" />
                <span class="switch-track"></span>
              </label>
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <span class="label">Directions</span>
              <small>Choose which arms are drawn.</small>
            </div>
            <div class="setting-control">
              <div class="direction-group">
                <button
                  class="toggle-button"
                  :class="{ active: model.arms.right }"
                  type="button"
                  @click="model.arms.right = !model.arms.right"
                >
                  Right
                </button>
                <button
                  class="toggle-button"
                  :class="{ active: model.arms.up }"
                  type="button"
                  @click="model.arms.up = !model.arms.up"
                >
                  Up
                </button>
                <button
                  class="toggle-button"
                  :class="{ active: model.arms.left }"
                  type="button"
                  @click="model.arms.left = !model.arms.left"
                >
                  Left
                </button>
                <button
                  class="toggle-button"
                  :class="{ active: model.arms.down }"
                  type="button"
                  @click="model.arms.down = !model.arms.down"
                >
                  Down
                </button>
              </div>
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Gap</label>
              <small>Pixels from the center.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                v-model="model.arms.gap"
                :min="0"
                :soft-max="64"
                :soft-min="0"
                :expand="32"
                :revision="revision"
              />
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Reach</label>
              <small>Distance from center to the outer end.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                v-model="model.arms.length"
                :min="1"
                :soft-max="128"
                :soft-min="1"
                :expand="64"
                :revision="revision"
              />
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Thickness</label>
              <small>Pixels.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                v-model="model.arms.thickness"
                :min="1"
                :soft-max="16"
                :soft-min="1"
                :expand="8"
                :revision="revision"
              />
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy"><span class="label">Color</span></div>
            <div class="setting-control">
              <div class="color-control">
                <label class="color-well">
                  <input v-model="model.arms.color" type="color" />
                </label>
                <span class="hex-value">{{ formatColor(model.arms.color) }}</span>
              </div>
            </div>
          </div>
        </div>
      </section>

      <section v-show="activeTab === 'image'" class="tab-panel active">
        <div class="group">
          <h2 class="group-title">Image layer</h2>
          <div class="setting-row">
            <div class="setting-copy">
              <span class="label">Source</span>
              <small>Composited below rings and arms.</small>
            </div>
            <div class="setting-control">
              <div class="path-control">
                <input v-model="model.image.path" type="text" spellcheck="false" />
                <button
                  class="browse-button"
                  type="button"
                  aria-label="Browse image"
                  @click="emit('browse')"
                >
                  <svg viewBox="0 0 20 20" fill="none" stroke="currentColor" stroke-width="1.5">
                    <path d="M2.5 6.5h5l1.5 2h8.5v7.5a1 1 0 0 1-1 1h-13a1 1 0 0 1-1-1z"></path>
                    <path d="M2.5 6.5V4.5a1 1 0 0 1 1-1h4l1.5 2h7.5a1 1 0 0 1 1 1v2"></path>
                  </svg>
                </button>
                <button
                  class="browse-button"
                  type="button"
                  title="Clear image"
                  aria-label="Clear image"
                  :disabled="!model.image.path && !model.image.dataUrl"
                  @click="emit('clear')"
                >
                  <svg viewBox="0 0 20 20" fill="none" stroke="currentColor" stroke-width="1.5">
                    <path d="M5 5l10 10M15 5 5 15"></path>
                  </svg>
                </button>
              </div>
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <span class="label">File</span>
              <small>
                {{
                  model.image.path
                    ? model.image.width > 0
                      ? `${model.image.width} × ${model.image.height} px`
                      : "Image could not be loaded"
                    : "No image selected"
                }}
              </small>
            </div>
            <div class="setting-control">
              <div class="image-info" :style="{ opacity: model.image.path ? 1 : 0.45 }">
                <span class="image-thumb">
                  <img v-if="model.image.dataUrl" :src="model.image.dataUrl" alt="" />
                </span>
                <span class="image-info-copy">
                  <strong>
                    {{
                      model.image.path
                        ? model.image.path.split(/[\\/]/).pop()
                        : "No image"
                    }}
                  </strong>
                  <small>
                    {{
                      model.image.width > 0
                        ? `${model.image.width} × ${model.image.height} pixels`
                        : "No image loaded"
                    }}
                  </small>
                </span>
              </div>
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label for="lockImageAspect">Lock aspect ratio</label>
              <small>Scale width and height together.</small>
            </div>
            <div class="setting-control">
              <label class="switch">
                <input id="lockImageAspect" v-model="lockAspect" type="checkbox" />
                <span class="switch-track"></span>
              </label>
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Width scale</label>
              <small>Percent of the source width.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                :model-value="model.image.scaleX"
                :min="1"
                :soft-max="200"
                :soft-min="1"
                :expand="100"
                :revision="revision"
                @update:model-value="updateImageScale('x', $event)"
              />
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Height scale</label>
              <small>Percent of the source height.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                :model-value="model.image.scaleY"
                :min="1"
                :soft-max="200"
                :soft-min="1"
                :expand="100"
                :revision="revision"
                @update:model-value="updateImageScale('y', $event)"
              />
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Horizontal offset</label>
              <small>Offset applied to the center of the image.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                v-model="model.image.x"
                :soft-max="256"
                :soft-min="-256"
                :expand="64"
                symmetric
                :revision="revision"
              />
            </div>
          </div>
          <div class="setting-row">
            <div class="setting-copy">
              <label>Vertical offset</label>
              <small>Offset applied to the center of the image.</small>
            </div>
            <div class="setting-control">
              <RangeNumber
                v-model="model.image.y"
                :soft-max="256"
                :soft-min="-256"
                :expand="64"
                symmetric
                :revision="revision"
              />
            </div>
          </div>
        </div>
      </section>
    </div>
  </main>
</template>
