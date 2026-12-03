/**
 * Headless IOProvider — no terminal, no DOM.
 *
 * Used by `createEmception({ tty: 'none' })` and by the Node runtime
 * (headless graders) when no interactive console is wanted. Stdout / stderr
 * fan out to optional sink callbacks; input always returns EOF.
 *
 * Lives in @emception/core because both browser and node need it and it has
 * zero platform dependencies.
 */
export class HeadlessIOProvider {
    supportsSynchronousExclusiveStdin = false;
    onStdout;
    onStderr;
    constructor(opts = {}) {
        this.onStdout = opts.onStdout ?? (() => { });
        this.onStderr = opts.onStderr ?? (() => { });
    }
    /** Always returns EOF — no interactive input on a headless TTY. */
    readByte() {
        return null;
    }
    write(text) {
        this.onStdout(text);
    }
    writeLine(text) {
        this.onStdout(text + '\n');
    }
    writeError(text) {
        this.onStderr(text + '\n');
    }
    clear() {
        // no-op: nothing to clear in a headless sink
    }
    setStdinEcho(_enabled) {
        // no-op: no terminal to echo to
    }
    enterExclusiveStdin() {
        // no-op
    }
    exitExclusiveStdin() {
        // no-op
    }
    readByteExclusive() {
        return null;
    }
}
//# sourceMappingURL=headless.js.map