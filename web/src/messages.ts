export interface GameFile { name: string; data: Uint8Array<ArrayBuffer> }
/** page to worker, once */
export interface StartMessage { buffer: SharedArrayBuffer; files: GameFile[] }
/** worker to page */
export interface WorkerMessage { error: string }
