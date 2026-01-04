#!/usr/bin/env python3
"""
Extract the conversation journey from Claude Code JSONL session files.
Focuses on user messages and meaningful assistant responses to tell the project story.
"""

import json
import sys
from pathlib import Path
from datetime import datetime

def extract_user_text(message):
    """Extract readable text from user message."""
    if message is None:
        return None

    if isinstance(message, str):
        return message

    if isinstance(message, dict):
        content = message.get('content')
        if isinstance(content, str):
            return content
        if isinstance(content, list):
            texts = []
            for item in content:
                if isinstance(item, dict):
                    if item.get('type') == 'text':
                        texts.append(item.get('text', ''))
                    elif item.get('type') == 'tool_result':
                        # Skip tool results - not interesting for story
                        pass
                elif isinstance(item, str):
                    texts.append(item)
            return '\n'.join(texts) if texts else None
    return None

def extract_assistant_text(message):
    """Extract readable text from assistant message."""
    if message is None:
        return None

    content = message.get('content', [])
    if isinstance(content, str):
        return content

    texts = []
    tool_uses = []

    for item in content:
        if isinstance(item, dict):
            if item.get('type') == 'text':
                texts.append(item.get('text', ''))
            elif item.get('type') == 'tool_use':
                tool_name = item.get('name', 'unknown')
                tool_uses.append(tool_name)

    result = '\n'.join(texts) if texts else ''
    if tool_uses:
        result += f"\n[Tools used: {', '.join(tool_uses)}]"

    return result if result.strip() else None

def process_session(filepath):
    """Process a session file and extract the conversation."""
    messages = []

    with open(filepath, 'r') as f:
        for line in f:
            try:
                entry = json.loads(line.strip())
            except json.JSONDecodeError:
                continue

            msg_type = entry.get('type')
            timestamp = entry.get('timestamp', '')

            if msg_type == 'user':
                text = extract_user_text(entry.get('message'))
                if text and len(text.strip()) > 10:  # Skip very short messages
                    # Skip tool results and system messages
                    if not text.startswith('Base directory for this skill'):
                        messages.append({
                            'type': 'user',
                            'timestamp': timestamp,
                            'text': text[:500] + '...' if len(text) > 500 else text
                        })

            elif msg_type == 'assistant':
                text = extract_assistant_text(entry.get('message'))
                if text and len(text.strip()) > 20:
                    messages.append({
                        'type': 'assistant',
                        'timestamp': timestamp,
                        'text': text[:500] + '...' if len(text) > 500 else text
                    })

    return messages

def main():
    session_dir = Path('Path.home() / '.claude' / 'projects' / 'ble-pokemon'')

    # Get all main session files (not agent files)
    session_files = sorted(
        [f for f in session_dir.glob('*.jsonl') if 'agent' not in f.name],
        key=lambda f: f.stat().st_mtime
    )

    print(f"Found {len(session_files)} session files\n")

    for sf in session_files:
        size_mb = sf.stat().st_size / (1024 * 1024)
        print(f"{sf.name}: {size_mb:.1f} MB")

    print("\n" + "="*80)
    print("Processing largest session for sample...")
    print("="*80 + "\n")

    # Process the largest file first
    largest = max(session_files, key=lambda f: f.stat().st_size)
    messages = process_session(largest)

    print(f"Extracted {len(messages)} meaningful messages\n")

    # Show first 20 user messages to understand the journey
    user_msgs = [m for m in messages if m['type'] == 'user']
    print(f"User messages: {len(user_msgs)}\n")

    print("First 30 user messages:")
    print("-" * 40)
    for i, msg in enumerate(user_msgs[:30], 1):
        ts = msg['timestamp'][:10] if msg['timestamp'] else 'unknown'
        text = msg['text'].replace('\n', ' ')[:100]
        print(f"{i}. [{ts}] {text}...")

if __name__ == '__main__':
    main()
