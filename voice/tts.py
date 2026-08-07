"""Text-to-speech using pyttsx3 (offline, works with no API calls)."""

import pyttsx3

_engine = pyttsx3.init()
_engine.setProperty("rate", 175)


def speak(text: str) -> None:
    print(f"Adam: {text}")
    _engine.say(text)
    _engine.runAndWait()
