"""Adam's brain: talks to Claude, will route tool calls starting Week 2."""

import os
from anthropic import Anthropic

MODEL = "claude-sonnet-5"

_client = Anthropic(api_key=os.environ.get("ANTHROPIC_API_KEY"))

SYSTEM_PROMPT = (
    "You are Adam, a concise personal voice assistant. "
    "Keep responses short and conversational since they will be "
    "spoken aloud, not read."
)


def ask(user_text: str, history: list[dict] | None = None) -> str:
    """Send a message to Claude and return the text response.

    `history` is a list of {"role": ..., "content": ...} dicts from
    prior turns. Week 3 will wire this up to the memory module so
    Adam has continuity across sessions, not just within one run.
    """
    messages = (history or []) + [{"role": "user", "content": user_text}]

    response = _client.messages.create(
        model=MODEL,
        max_tokens=300,
        system=SYSTEM_PROMPT,
        messages=messages,
        # Week 2: add `tools=[...]` here so Adam can call functions
        # like open_app() or check_battery() instead of just talking.
    )

    return "".join(block.text for block in response.content if block.type == "text")
