<script setup lang="ts">
import { computed, ref, watch } from "vue";

const props = withDefaults(
  defineProps<{
    modelValue: number;
    min?: number;
    max?: number;
    softMax: number;
    softMin?: number;
    expand: number;
    step?: number;
    symmetric?: boolean;
    revision?: number;
  }>(),
  {
    step: 1,
    symmetric: false,
    revision: 0,
  },
);

const emit = defineEmits<{
  "update:modelValue": [value: number];
}>();

const rangeMin = ref(props.symmetric ? -props.softMax : (props.softMin ?? props.min ?? 0));
const rangeMax = ref(props.softMax);

function expandRange(value: number) {
  if (props.symmetric) {
    const needed = Math.ceil(Math.abs(value) / props.expand) * props.expand;
    if (needed > rangeMax.value) {
      rangeMax.value = needed;
      rangeMin.value = -needed;
    }
    return;
  }
  if (value > rangeMax.value) {
    rangeMax.value = Math.ceil(value / props.expand) * props.expand;
  }
}

watch(
  () => props.modelValue,
  (value) => expandRange(value),
  { immediate: true },
);

watch(
  () => props.revision,
  () => {
    rangeMax.value = props.softMax;
    rangeMin.value = props.symmetric ? -props.softMax : (props.softMin ?? props.min ?? 0);
    expandRange(props.modelValue);
  },
);

function update(raw: string) {
  let value = Math.round(Number(raw));
  if (!Number.isFinite(value)) value = 0;
  if (props.min !== undefined) value = Math.max(props.min, value);
  if (props.max !== undefined) value = Math.min(props.max, value);
  expandRange(value);
  emit("update:modelValue", value);
}

const percent = computed(() => {
  const span = rangeMax.value - rangeMin.value;
  return span === 0 ? 0 : ((props.modelValue - rangeMin.value) / span) * 100;
});

const rangeStyle = computed(() => ({ "--pct": `${percent.value}%` }));
</script>

<template>
  <div class="slider-wrap">
    <input
      type="range"
      :min="rangeMin"
      :max="rangeMax"
      :step="step"
      :value="modelValue"
      :style="rangeStyle"
      @input="update(($event.target as HTMLInputElement).value)"
    />
    <input
      type="number"
      :min="min"
      :max="max"
      :step="step"
      :value="modelValue"
      @input="update(($event.target as HTMLInputElement).value)"
    />
  </div>
</template>
