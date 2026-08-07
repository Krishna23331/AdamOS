"""adam-os — Week 1: listen, transcribe, think, speak.

Wake-word detection lands in Week 2. For now, press Enter to start
each recording — this lets us test the rest of the pipeline first.
"""

import sys
import os

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from voice.stt import listen_and_transcribe
from voice.tts import speak
from core.llm import ask

EXIT_WORDS = {"exit", "quit", "stop", "goodbye"}


def main() -> None:
    print("adam-os — Week 1 build")
    print("Press Enter, then speak. Say 'exit' to quit.\n")

    history: list[dict] = []

    while True:
        input("Press Enter to talk to Adam...")

        user_text = listen_and_transcribe(duration_seconds=5.0)
        if not user_text:
            print("(didn't catch that)")
            continue

        print(f"You: {user_text}")

        if user_text.strip().lower() in EXIT_WORDS:
            speak("Goodbye.")
            break

        reply = ask(user_text, history)
        history.append({"role": "user", "content": user_text})
        history.append({"role": "assistant", "content": reply})

        speak(reply)


if __name__ == "__main__":
    main()
