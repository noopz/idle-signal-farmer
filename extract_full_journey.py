#!/usr/bin/env python3
"""
Extract the full conversation journey from all Claude Code sessions.
"""

import json
from pathlib import Path
from datetime import datetime
from collections import defaultdict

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
                elif isinstance(item, str):
                    texts.append(item)
            return '\n'.join(texts) if texts else None
    return None

def is_interesting_message(text):
    """Filter for interesting user messages."""
    if not text or len(text.strip()) < 15:
        return False

    # Skip tool results, system messages, command outputs
    skip_patterns = [
        'Base directory for this skill',
        '<bash-input>',
        '<bash-stdout>',
        '<bash-stderr>',
        'tool_use_id',
        'Caveat: The messages below',
        'command-message>',
        'local-command-',
        '[Request interrupted',
        'This session is being continued',
        '# Task Orchestrator',
    ]

    for pattern in skip_patterns:
        if pattern in text:
            return False

    return True

def process_all_sessions(session_dir):
    """Process all session files and extract user messages chronologically."""
    all_messages = []

    session_files = [f for f in session_dir.glob('*.jsonl') if 'agent' not in f.name]

    for sf in session_files:
        with open(sf, 'r') as f:
            for line in f:
                try:
                    entry = json.loads(line.strip())
                except json.JSONDecodeError:
                    continue

                if entry.get('type') == 'user':
                    text = extract_user_text(entry.get('message'))
                    timestamp = entry.get('timestamp', '')

                    if is_interesting_message(text):
                        all_messages.append({
                            'timestamp': timestamp,
                            'text': text,
                            'session': sf.name[:8]
                        })

    # Sort by timestamp
    all_messages.sort(key=lambda x: x['timestamp'])
    return all_messages

def categorize_message(text):
    """Try to categorize the message by topic."""
    text_lower = text.lower()

    if any(w in text_lower for w in ['pokedex', 'pokemon', 'creature', 'catch']):
        return 'GAME_CONCEPT'
    elif any(w in text_lower for w in ['ble', 'bluetooth', 'scan', 'rssi', 'device', 'beacon']):
        return 'BLE'
    elif any(w in text_lower for w in ['ui', 'display', 'screen', 'lvgl', 'button', 'touch']):
        return 'UI'
    elif any(w in text_lower for w in ['build', 'compile', 'error', 'warning', 'flash']):
        return 'BUILD'
    elif any(w in text_lower for w in ['commit', 'git', 'push']):
        return 'GIT'
    elif any(w in text_lower for w in ['plan', 'design', 'architect', 'refactor']):
        return 'DESIGN'
    elif any(w in text_lower for w in ['signal farmer', 'idle', 'cycles', 'upgrade', 'tier']):
        return 'SIGNAL_FARMER'
    elif any(w in text_lower for w in ['subagent', 'orchestrate', 'review']):
        return 'WORKFLOW'
    else:
        return 'OTHER'

def main():
    session_dir = Path('Path.home() / '.claude' / 'projects' / 'ble-pokemon'')

    print("Extracting all user messages...")
    messages = process_all_sessions(session_dir)
    print(f"Found {len(messages)} interesting user messages\n")

    # Group by date
    by_date = defaultdict(list)
    for msg in messages:
        date = msg['timestamp'][:10] if msg['timestamp'] else 'unknown'
        by_date[date].append(msg)

    print("="*80)
    print("PROJECT JOURNEY - User Messages by Date")
    print("="*80 + "\n")

    for date in sorted(by_date.keys()):
        msgs = by_date[date]
        print(f"\n{'='*40}")
        print(f"📅 {date} ({len(msgs)} messages)")
        print(f"{'='*40}")

        for i, msg in enumerate(msgs, 1):
            cat = categorize_message(msg['text'])
            text = msg['text'].replace('\n', ' ')
            # Truncate long messages
            if len(text) > 150:
                text = text[:150] + '...'
            print(f"\n[{cat}] {text}")

if __name__ == '__main__':
    main()
