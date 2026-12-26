export interface GameFile { name: string; data: Uint8Array<ArrayBuffer> }
/** page to worker, once */
export interface StartMessage {
  buffer: SharedArrayBuffer;
  files: GameFile[];
  /** the words after SCORCH on the command line */
  args: string[];
  /** `NAME=value`, as `SET` in DOS */
  environment: string[];
  /** for the random numbers, instead of the time */
  seed?: number;
}
/** worker to page */
export type WorkerMessage =
  | { kind: 'error'; text: string }
  | { kind: 'store'; file: GameFile }
  | { kind: 'delete'; name: string }
  | { kind: 'exit'; code: number };
