import type { CrosshairState, ImageState } from "./crosshair";
import { fromNativeTarget, type TargetWindow } from "./targets";

export function hasNativeBridge() {
  return typeof window.ccross_config_get === "function";
}

function rgbNumber(color: string) {
  return Number.parseInt(color.replace("#", "").slice(0, 6), 16);
}

function applyImage(state: ImageState, image: NativeImageInfo) {
  state.path = image.path;
  state.x = image.x;
  state.y = image.y;
  state.scaleX = image.scaleX;
  state.scaleY = image.scaleY;
  state.width = image.width;
  state.height = image.height;
  state.dataUrl = image.dataUrl;
}

export function applyNativeConfig(state: CrosshairState, config: NativeConfigInfo) {
  state.crossEnabled = config.crossEnabled;
  state.offsetX = config.offsetX;
  state.offsetY = config.offsetY;
  state.angle = config.angle;
  Object.assign(state.inner, config.inner);
  Object.assign(state.outer, config.outer);
  Object.assign(state.arms, config.arms);
  applyImage(state.image, config.image);
}

export async function getNativeConfig() {
  return window.ccross_config_get!();
}

export async function listNativeTargets(): Promise<TargetWindow[]> {
  const targets = await window.ccross_target_list!();
  return targets.map(fromNativeTarget);
}

export async function selectNativeTarget(id: string) {
  return window.ccross_target_select!(id);
}

export async function saveNativeConfig(state: CrosshairState) {
  return window.ccross_config_save!(
    state.crossEnabled,
    state.offsetX,
    state.offsetY,
    state.angle,
    state.inner.enabled,
    state.inner.radius,
    state.inner.thickness,
    rgbNumber(state.inner.color),
    state.outer.enabled,
    state.outer.radius,
    state.outer.thickness,
    rgbNumber(state.outer.color),
    state.arms.enabled,
    state.arms.right,
    state.arms.up,
    state.arms.left,
    state.arms.down,
    state.arms.gap,
    state.arms.length,
    state.arms.thickness,
    rgbNumber(state.arms.color),
    state.image.path,
    state.image.x,
    state.image.y,
    state.image.scaleX,
    state.image.scaleY,
  );
}

export async function browseNativeImage() {
  return window.ccross_image_browse!();
}

export async function openNativeConfigFolder() {
  return window.ccross_open_config_folder!();
}

export function applyImageResult(state: CrosshairState, image: NativeBrowseResult | NativeImageInfo) {
  state.image.path = image.path;
  state.image.width = image.width;
  state.image.height = image.height;
  state.image.dataUrl = image.dataUrl;
  if ("x" in image && "y" in image) {
    state.image.x = image.x;
    state.image.y = image.y;
  }
  if ("scaleX" in image && "scaleY" in image) {
    state.image.scaleX = image.scaleX;
    state.image.scaleY = image.scaleY;
  }
}
