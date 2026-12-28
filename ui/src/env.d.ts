/// <reference types="vite/client" />

declare module "*.vue" {
  import type { DefineComponent } from "vue";

  const component: DefineComponent<object, object, unknown>;
  export default component;
}

interface NativeTargetInfo {
  id: string;
  title: string;
  process: string;
  pid: number;
  width: number;
  height: number;
}

interface NativeImageInfo {
  path: string;
  x: number;
  y: number;
  scaleX: number;
  scaleY: number;
  width: number;
  height: number;
  dataUrl: string;
  loaded?: boolean;
}

interface NativeConfigInfo {
  crossEnabled: boolean;
  offsetX: number;
  offsetY: number;
  angle: number;
  inner: {
    enabled: boolean;
    radius: number;
    thickness: number;
    color: string;
  };
  outer: {
    enabled: boolean;
    radius: number;
    thickness: number;
    color: string;
  };
  arms: {
    enabled: boolean;
    right: boolean;
    up: boolean;
    left: boolean;
    down: boolean;
    gap: number;
    length: number;
    thickness: number;
    color: string;
  };
  image: NativeImageInfo;
}

interface NativeSaveResult {
  ok: boolean;
  error?: string;
  image?: NativeImageInfo;
}

interface NativeBrowseResult {
  canceled: boolean;
  path: string;
  loaded?: boolean;
  width: number;
  height: number;
  dataUrl: string;
}

interface Window {
  ccross_target_list?: () => Promise<NativeTargetInfo[]>;
  ccross_target_select?: (id: string) => Promise<boolean>;
  ccross_config_get?: () => Promise<NativeConfigInfo>;
  ccross_config_save?: (...args: Array<string | number | boolean>) => Promise<NativeSaveResult>;
  ccross_image_browse?: () => Promise<NativeBrowseResult>;
  ccross_open_config_folder?: () => Promise<boolean>;
  ccross_ui_ready?: () => Promise<void>;
}
