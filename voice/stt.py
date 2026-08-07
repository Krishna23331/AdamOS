"""Speech-to-text using faster-whisper (C++-backed, fast even on CPU)."""

import numpy as np
import sounddevice as sd
from faster_whisper import WhisperModel

SAMPLE_RATE = 16000

# "base" is a good speed/accuracy tradeoff for Week 1. Swap to "small"
# or "medium" later if accuracy matters more than latency.
_model = WhisperModel("base", device="cpu", compute_type="int8")


def record_audio(duration_seconds: float = 5.0) -> np.ndarray:
    """Record from the default mic for a fixed duration.

    Week 2+ will replace this with silence-detection so the user
    doesn't have to guess how long to talk.
    """
    print(f"Listening for {duration_seconds}s...")
    audio = sd.rec(
        int(duration_seconds * SAMPLE_RATE),
        samplerate=SAMPLE_RATE,
        channels=1,
        dtype="float32",
    )
    sd.wait()
    return audio.flatten()


def transcribe(audio: np.ndarray) -> str:
    """Transcribe recorded audio to text."""
    segments, _ = _model.transcribe(audio, language="en")
    text = " ".join(segment.text.strip() for segment in segments)
    return text.strip()


def listen_and_transcribe(duration_seconds: float = 5.0) -> str:
    audio = record_audio(duration_seconds)
    return transcribe(audio)
