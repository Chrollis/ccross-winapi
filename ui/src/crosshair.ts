export interface RingState {
  enabled: boolean;
  radius: number;
  thickness: number;
  color: string;
}

export interface ArmsState {
  enabled: boolean;
  right: boolean;
  up: boolean;
  left: boolean;
  down: boolean;
  gap: number;
  length: number;
  thickness: number;
  color: string;
}

export interface ImageState {
  path: string;
  x: number;
  y: number;
  scaleX: number;
  scaleY: number;
  width: number;
  height: number;
  dataUrl: string;
}

export interface CrosshairState {
  crossEnabled: boolean;
  offsetX: number;
  offsetY: number;
  angle: number;
  inner: RingState;
  outer: RingState;
  arms: ArmsState;
  image: ImageState;
}

export type PresetName = "default" | "dot" | "cross";

interface GeometryPreset {
  offsetX: number;
  offsetY: number;
  angle: number;
  inner: Pick<RingState, "enabled" | "radius" | "thickness">;
  outer: Pick<RingState, "enabled" | "radius" | "thickness">;
  arms: Pick<
    ArmsState,
    "enabled" | "right" | "up" | "left" | "down" | "gap" | "length" | "thickness"
  >;
}

export const defaultCrosshair: CrosshairState = {
  crossEnabled: true,
  offsetX: 0,
  offsetY: 0,
  angle: 0,
  inner: { enabled: true, radius: 1, thickness: 2, color: "#00ff00" },
  outer: { enabled: true, radius: 20, thickness: 2, color: "#00ff00" },
  arms: {
    enabled: true,
    right: true,
    up: true,
    left: true,
    down: true,
    gap: 5,
    length: 18,
    thickness: 2,
    color: "#00ff00",
  },
  image: { path: "", x: 0, y: 0, scaleX: 100, scaleY: 100, width: 0, height: 0, dataUrl: "" },
};

const geometryPresets: Record<PresetName, GeometryPreset> = {
  default: {
    offsetX: 0,
    offsetY: 0,
    angle: 0,
    inner: { enabled: true, radius: 1, thickness: 2 },
    outer: { enabled: true, radius: 20, thickness: 2 },
    arms: {
      enabled: true,
      right: true,
      up: true,
      left: true,
      down: true,
      gap: 5,
      length: 18,
      thickness: 2,
    },
  },
  dot: {
    offsetX: 0,
    offsetY: 0,
    angle: 0,
    inner: { enabled: true, radius: 1, thickness: 2 },
    outer: { enabled: false, radius: 20, thickness: 2 },
    arms: {
      enabled: false,
      right: true,
      up: true,
      left: true,
      down: true,
      gap: 5,
      length: 18,
      thickness: 2,
    },
  },
  cross: {
    offsetX: 0,
    offsetY: 0,
    angle: 0,
    inner: { enabled: false, radius: 1, thickness: 2 },
    outer: { enabled: false, radius: 20, thickness: 2 },
    arms: {
      enabled: true,
      right: true,
      up: true,
      left: true,
      down: true,
      gap: 6,
      length: 24,
      thickness: 2,
    },
  },
};

export function applyPreset(state: CrosshairState, name: PresetName): void {
  const geometry = geometryPresets[name];
  state.offsetX = geometry.offsetX;
  state.offsetY = geometry.offsetY;
  state.angle = geometry.angle;
  Object.assign(state.inner, geometry.inner);
  Object.assign(state.outer, geometry.outer);
  Object.assign(state.arms, geometry.arms);
}

export function resetCrosshair(state: CrosshairState): void {
  Object.assign(state, structuredClone(defaultCrosshair));
}
