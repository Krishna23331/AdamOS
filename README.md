# adam-os

An open-source, AI-native assistant layer — the long-term goal is an OS
experience built around Adam as the primary interface, starting as a
Python assistant on desktop/laptop and eventually extending to a
repurposed Android phone running a Linux-based OS.

This is **not** a from-scratch kernel. It's a deeply integrated
assistant layer on top of existing OSes, built incrementally in public,
one week at a time.

## Status: Week 1 — core voice loop

Say "Adam" (or press Enter for now, wake-word detection lands Week 2),
speak your request, Adam transcribes it, sends it to Claude, and
speaks the response back.

## Repo structure

```
adam-os/
├── core/       # orchestration: the main loop, LLM calls, tool calling
├── voice/      # wake word, speech-to-text, text-to-speech
├── memory/     # persistent memory (SQLite)
├── actions/    # sandboxed system-control functions (Week 2+)
└── docs/       # weekly build logs
```

## Setup

```bash
python -m venv venv
source venv/bin/activate        # Windows: venv\Scripts\activate
pip install -r requirements.txt
export ANTHROPIC_API_KEY=your_key_here
python core/adam.py
```

## Weekly roadmap

| Week | Goal |
|---|---|
| 1 | Core voice loop: listen → transcribe → LLM → speak |
| 2 | Tool calling: real actions (open app, check battery, etc.) |
| 3 | Persistent memory across sessions |
| 4 | Packaging, install script, v0.1 release |

## License

Dual-licensed:
- **AGPL v3** for open-source / personal use — see `LICENSE`
- **Commercial license** required for closed-source or embedded
  commercial use — see `COMMERCIAL-LICENSE.md`
