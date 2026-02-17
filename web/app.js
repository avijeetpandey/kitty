/**
 * Kitty Web Playground: CodeMirror 6 editor + WASM interpreter.
 * Load kitty.js and kitty.wasm from the same directory (copy from build_wasm).
 */

const defaultCode = `😺 "Hello Kitty!"
📦 score 👈 10
😺 score
🔄 2 {
    😺 "Meow!"
}
`;

let editorView = null;
let Module = null;

async function initEditor() {
    const host = document.getElementById('editorHost');
    if (!host) return;

    try {
        const { EditorView, EditorState, keymap } = await import('https://esm.sh/@codemirror/view@6.23.0');
        const { defaultKeymap, indentWithTab } = await import('https://esm.sh/@codemirror/commands@6.3.2');
        const { StreamLanguage } = await import('https://esm.sh/@codemirror/language@6.10.0');

        /* Simple Kitty language: emoji (keyword), numbers, strings, operators. */
        const kittyLang = StreamLanguage.define({
            token(stream) {
                if (stream.eol()) return null;
                const ch = stream.next();
                if (ch === '"') {
                    stream.eatWhile((c) => c !== '"' && c !== '\n');
                    if (stream.peek() === '"') stream.next();
                    return 'string';
                }
                if (/\d/.test(ch)) {
                    stream.eatWhile(/\d/);
                    if (stream.eat('.')) stream.eatWhile(/\d/);
                    return 'number';
                }
                if (/[\u{1F300}-\u{1F9FF}]/u.test(ch) || /[\u2600-\u26FF\u2700-\u27BF]/.test(ch)) {
                    while (!stream.eol()) {
                        const n = stream.next();
                        if (!/[\u{1F300}-\u{1F9FF}\u2600-\u27BF\uFE00-\uFE0F]/.test(n) && !/[\u200D\u2640\u2642]/.test(n))
                            break;
                    }
                    return 'keyword';
                }
                if (ch === '=' && stream.eat('=')) return 'operator';
                if (ch === '!' && stream.eat('=')) return 'operator';
                if (ch === '<') { stream.eat('='); return 'operator'; }
                if (ch === '>') { stream.eat('='); return 'operator'; }
                if (/[+\-*/(){}]/.test(ch)) return 'operator';
                if (/[a-zA-Z_]/.test(ch)) {
                    stream.eatWhile(/[a-zA-Z0-9_]/);
                    return 'variableName';
                }
                return null;
            }
        });

        const state = EditorState.create({
            doc: defaultCode,
            extensions: [
                kittyLang,
                EditorView.lineWrapping,
                keymap.of([...defaultKeymap, indentWithTab]),
                EditorView.theme({
                    '&': { backgroundColor: '#1e1e2e' },
                    '.cm-content': { caretColor: '#89b4fa' },
                    '&.cm-focused .cm-selectionBackground, .cm-selectionBackground': { backgroundColor: '#3d3d5c' },
                    '.cm-keyword': { color: '#89b4fa' },
                    '.cm-number': { color: '#a6e3a1' },
                    '.cm-string': { color: '#f9e2af' },
                    '.cm-operator': { color: '#94e2d5' },
                    '.cm-variableName': { color: '#cba6f7' }
                })
            ]
        });

        editorView = new EditorView({
            state,
            parent: host
        });
    } catch (e) {
        console.warn('CodeMirror load failed, using textarea', e);
        const ta = document.createElement('textarea');
        ta.id = 'editorFallback';
        ta.value = defaultCode;
        ta.spellcheck = false;
        ta.style.cssText = 'width:100%;height:100%;min-height:200px;background:#252536;color:#e4e4e7;border:none;padding:12px;font-family:monospace;font-size:14px;resize:vertical;';
        host.appendChild(ta);
    }
}

function getEditorContent() {
    if (editorView) return editorView.state.doc.toString();
    const ta = document.getElementById('editorFallback');
    return ta ? ta.value : '';
}

function getOutputEl() {
    return document.getElementById('output');
}

function getVariablesEl() {
    return document.getElementById('variables');
}

function getSpeedMs() {
    const el = document.getElementById('speedMs');
    return el ? Math.max(0, parseInt(el.value, 10) || 0) : 200;
}

function isSlowMode() {
    const cb = document.getElementById('slowMode');
    return cb ? cb.checked : false;
}

function setRunning(running) {
    const btn = document.getElementById('runBtn');
    if (btn) btn.disabled = running;
}

function runCode() {
    const outputEl = getOutputEl();
    const varsEl = getVariablesEl();
    if (!outputEl || !Module || !Module.run_code) return;

    outputEl.textContent = '';
    outputEl.classList.remove('error');
    varsEl.textContent = '';

    Module.kittyOutputCallback = (text) => {
        outputEl.textContent += text;
        outputEl.scrollTop = outputEl.scrollHeight;
    };

    Module.kittyDebugCallback = (line, envStr) => {
        const lines = envStr.trim().split('\n').filter(Boolean);
        varsEl.innerHTML = lines.map((l) => {
            const i = l.indexOf('=');
            if (i < 0) return '';
            const name = l.slice(0, i).trim();
            const value = l.slice(i + 1).trim();
            return `<div class="var-line"><span class="var-name">${escapeHtml(name)}</span> = <span class="var-value">${escapeHtml(value)}</span></div>`;
        }).join('');
    };

    const code = getEditorContent();
    const speed = isSlowMode() ? getSpeedMs() : 0;
    Module.set_speed(speed);

    setRunning(true);
    setTimeout(() => {
        try {
            const err = Module.run_code(code);
            if (err) {
                outputEl.textContent = err;
                outputEl.classList.add('error');
            }
        } finally {
            setRunning(false);
        }
    }, 0);
}

function escapeHtml(s) {
    const div = document.createElement('div');
    div.textContent = s;
    return div.innerHTML;
}

async function loadWasm() {
    return new Promise((resolve, reject) => {
        const script = document.createElement('script');
        script.src = 'kitty.js';
        script.onload = () => {
            if (typeof Module !== 'undefined') {
                Module = window.Module;
                if (Module.onRuntimeInitialized) Module.onRuntimeInitialized = resolve;
                else if (Module.ready) Module.ready.then(resolve).catch(reject);
                else resolve();
            } else reject(new Error('Module not defined'));
        };
        script.onerror = () => reject(new Error('Failed to load kitty.js'));
        document.head.appendChild(script);
    });
}

async function main() {
    await initEditor();

    document.getElementById('runBtn').addEventListener('click', () => runCode());

    try {
        await loadWasm();
    } catch (e) {
        getOutputEl().textContent = 'Load kitty.js and kitty.wasm first (build with Emscripten and copy to web/).';
        getOutputEl().classList.add('error');
    }
}

main();
