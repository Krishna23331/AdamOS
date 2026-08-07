# Week 1 build log

**Goal:** core voice loop - listen, transcribe, ask Claude, speak back.

**Shipped:**
- voice/stt.py - faster-whisper transcription
- voice/tts.py - offline text-to-speech
- core/llm.py - Claude API wrapper (tool calling scaffolded, not wired yet)
- core/adam.py - main loop tying it together

**Not yet done (next week):**
- Real wake-word detection (currently: press Enter instead)
- Tool calling / actual system actions
- Persistent memory
