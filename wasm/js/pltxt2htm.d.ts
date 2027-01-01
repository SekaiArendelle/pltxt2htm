export interface ParseContext {
    host?: string;
    project?: string;
    visitor?: string;
    author?: string;
    /** Joined with commas; an empty list renders as "None". */
    coauthors?: readonly string[];
}

export interface Pltxt2htm {
    readonly version: string;
    commonParser(text: string): string;
    fixedadvParser(text: string, context?: ParseContext): string;
}

export interface ModuleOptions {
    locateFile?: (path: string, prefix: string) => string;
    wasmBinary?: Uint8Array;
    onAbort?: (reason: unknown) => void;
}

export default function createPltxt2htm(options?: ModuleOptions): Promise<Pltxt2htm>;
