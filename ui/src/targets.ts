export interface TargetWindow {
  id: string;
  title: string;
  process: string;
  pid: number;
  width: number;
  height: number;
  glyph: string;
  color: string;
}

const palette = ["#d83b01", "#5c2d91", "#0078d4", "#2b7a78", "#005fb8", "#b4009e"];

function glyphFor(title: string) {
  const letters = title
    .split(/\s+/)
    .filter(Boolean)
    .map((part) => part[0])
    .join("")
    .slice(0, 2)
    .toUpperCase();
  return letters || "?";
}

function colorFor(title: string) {
  let hash = 0;
  for (const character of title) {
    hash = (hash * 31 + character.charCodeAt(0)) >>> 0;
  }
  return palette[hash % palette.length];
}

export function fromNativeTarget(target: NativeTargetInfo): TargetWindow {
  return {
    ...target,
    glyph: glyphFor(target.title || target.process),
    color: colorFor(target.title || target.process),
  };
}

export const emptyTarget: TargetWindow = {
  id: "",
  title: "Select a window",
  process: "",
  pid: 0,
  width: 1920,
  height: 1080,
  glyph: "?",
  color: "#777777",
};

export const targetWindows: TargetWindow[] = [
  {
    id: "1001",
    title: "Counter-Strike 2",
    process: "cs2.exe",
    pid: 18420,
    width: 2560,
    height: 1440,
    glyph: "CS",
    color: "#d83b01",
  },
  {
    id: "1002",
    title: "OBS Studio",
    process: "obs64.exe",
    pid: 9324,
    width: 1920,
    height: 1080,
    glyph: "OB",
    color: "#5c2d91",
  },
  {
    id: "1003",
    title: "Visual Studio Code",
    process: "Code.exe",
    pid: 14272,
    width: 1920,
    height: 1080,
    glyph: "VS",
    color: "#0078d4",
  },
  {
    id: "1004",
    title: "Notepad",
    process: "notepad.exe",
    pid: 12880,
    width: 1180,
    height: 760,
    glyph: "NP",
    color: "#2b7a78",
  },
  {
    id: "1005",
    title: "CCross",
    process: "ccross_winapi.exe",
    pid: 21108,
    width: 1180,
    height: 780,
    glyph: "CC",
    color: "#005fb8",
  },
];
