export interface TargetWindow {
  title: string;
  process: string;
  width: number;
  height: number;
  glyph: string;
  color: string;
}

export const targetWindows: TargetWindow[] = [
  {
    title: "Counter-Strike 2",
    process: "cs2.exe · PID 18420",
    width: 2560,
    height: 1440,
    glyph: "CS",
    color: "#d83b01",
  },
  {
    title: "OBS Studio",
    process: "obs64.exe · PID 9324",
    width: 1920,
    height: 1080,
    glyph: "OB",
    color: "#5c2d91",
  },
  {
    title: "Visual Studio Code",
    process: "Code.exe · PID 14272",
    width: 1920,
    height: 1080,
    glyph: "VS",
    color: "#0078d4",
  },
  {
    title: "Notepad",
    process: "notepad.exe · PID 12880",
    width: 1180,
    height: 760,
    glyph: "NP",
    color: "#2b7a78",
  },
  {
    title: "CCross",
    process: "ccross_winapi.exe · PID 21108",
    width: 1180,
    height: 780,
    glyph: "CC",
    color: "#005fb8",
  },
];
