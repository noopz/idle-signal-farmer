#!/usr/bin/env python3
"""
Find implementation loops - sequences of code changes without user input.
"""

import json
from pathlib import Path
from datetime import datetime
from collections import Counter

def parse_timestamp(ts):
    if not ts:
        return None
    try:
        return datetime.fromisoformat(ts.replace('Z', '+00:00'))
    except:
        return None

def extract_tools(message):
    """Extract tool uses from assistant message."""
    tools = []
    if not message:
        return tools

    content = message.get('content', [])
    if isinstance(content, list):
        for item in content:
            if isinstance(item, dict) and item.get('type') == 'tool_use':
                tools.append(item.get('name', 'unknown'))
    return tools

def extract_text(message):
    """Extract text from assistant message."""
    if not message:
        return ""
    content = message.get('content', [])
    if isinstance(content, str):
        return content
    if isinstance(content, list):
        texts = []
        for item in content:
            if isinstance(item, dict) and item.get('type') == 'text':
                texts.append(item.get('text', ''))
        return ' '.join(texts)
    return ""

def is_user_message(entry):
    """Check if this is a real user message (not tool result)."""
    if entry.get('type') != 'user':
        return False

    message = entry.get('message')
    if not message:
        return False

    # Check if it's a tool_result (not real user input)
    content = message.get('content', message)
    if isinstance(content, list):
        for item in content:
            if isinstance(item, dict):
                if item.get('type') == 'tool_result':
                    return False
    elif isinstance(content, str):
        # Real user text message
        if len(content.strip()) > 5:
            return True

    return True

def analyze_implementation_loops(filepath):
    """Find sequences of implementation work."""
    messages = []
    with open(filepath, 'r') as f:
        for line in f:
            try:
                entry = json.loads(line.strip())
                messages.append(entry)
            except:
                continue

    loops = []
    current_loop = {
        'start': None,
        'end': None,
        'tools': [],
        'edits': 0,
        'reads': 0,
        'writes': 0,
        'bashes': 0,
        'tasks': 0,
        'assistant_turns': 0,
        'trigger': None  # What the user said to start this
    }

    last_user_text = None

    for entry in messages:
        msg_type = entry.get('type')
        timestamp = entry.get('timestamp')

        if msg_type == 'user' and is_user_message(entry):
            # Real user input - end current loop if significant
            if current_loop['edits'] > 0 or current_loop['writes'] > 0:
                current_loop['end'] = timestamp
                current_loop['trigger'] = last_user_text
                loops.append(current_loop.copy())

            # Reset for next loop
            current_loop = {
                'start': None,
                'end': None,
                'tools': [],
                'edits': 0,
                'reads': 0,
                'writes': 0,
                'bashes': 0,
                'tasks': 0,
                'assistant_turns': 0,
                'trigger': None
            }

            # Save this user message for context
            msg = entry.get('message', {})
            if isinstance(msg, dict):
                content = msg.get('content', '')
                if isinstance(content, str):
                    last_user_text = content[:200]
            elif isinstance(msg, str):
                last_user_text = msg[:200]

        elif msg_type == 'assistant':
            if current_loop['start'] is None:
                current_loop['start'] = timestamp

            current_loop['assistant_turns'] += 1
            tools = extract_tools(entry.get('message'))

            for tool in tools:
                current_loop['tools'].append(tool)
                if tool == 'Edit':
                    current_loop['edits'] += 1
                elif tool == 'Read':
                    current_loop['reads'] += 1
                elif tool == 'Write':
                    current_loop['writes'] += 1
                elif tool == 'Bash':
                    current_loop['bashes'] += 1
                elif tool == 'Task':
                    current_loop['tasks'] += 1

    return loops

def format_duration(start_ts, end_ts):
    start = parse_timestamp(start_ts)
    end = parse_timestamp(end_ts)
    if start and end:
        delta = end - start
        minutes = delta.total_seconds() / 60
        if minutes < 1:
            return f"{delta.total_seconds():.0f}s"
        elif minutes < 60:
            return f"{minutes:.1f}m"
        else:
            return f"{minutes/60:.1f}h"
    return "?"

def main():
    session_dir = Path('Path.home() / '.claude' / 'projects' / 'ble-pokemon'')
    session_files = [f for f in session_dir.glob('*.jsonl') if 'agent' not in f.name]

    all_loops = []
    for sf in session_files:
        loops = analyze_implementation_loops(sf)
        all_loops.extend(loops)

    print("="*80)
    print("IMPLEMENTATION LOOPS ANALYSIS")
    print("="*80)

    # Score loops by implementation work
    def score_loop(loop):
        return (loop['edits'] * 3 + loop['writes'] * 3 +
                loop['bashes'] * 1 + loop['tasks'] * 2 + loop['reads'] * 0.5)

    scored_loops = [(score_loop(l), l) for l in all_loops]
    scored_loops.sort(key=lambda x: x[0], reverse=True)

    print(f"\nTotal implementation loops: {len(all_loops)}")

    print(f"\n🔥 TOP 15 MOST PRODUCTIVE LOOPS:")
    print("   (Ranked by implementation work: edits, writes, builds, tasks)")

    for i, (score, loop) in enumerate(scored_loops[:15], 1):
        duration = format_duration(loop['start'], loop['end'])
        print(f"\n   {i}. Score: {score:.0f} | Duration: {duration} | {loop['assistant_turns']} turns")
        print(f"      📝 Edits: {loop['edits']} | Writes: {loop['writes']} | Bash: {loop['bashes']} | Tasks: {loop['tasks']}")

        if loop['trigger']:
            trigger = loop['trigger'].replace('\n', ' ')[:100]
            print(f"      💬 Trigger: \"{trigger}...\"")

        # Top tools used
        tool_counts = Counter(loop['tools']).most_common(5)
        tool_str = ', '.join(f"{t}({c})" for t, c in tool_counts)
        print(f"      🔧 Tools: {tool_str}")

    # Stats
    print(f"\n📈 AGGREGATE STATS:")
    total_edits = sum(l['edits'] for l in all_loops)
    total_writes = sum(l['writes'] for l in all_loops)
    total_bashes = sum(l['bashes'] for l in all_loops)
    total_tasks = sum(l['tasks'] for l in all_loops)

    print(f"   Total Edits: {total_edits}")
    print(f"   Total Writes: {total_writes}")
    print(f"   Total Bash calls: {total_bashes}")
    print(f"   Total Task (subagent) calls: {total_tasks}")

    # Longest duration loops
    print(f"\n⏱️ LONGEST DURATION LOOPS:")
    duration_loops = []
    for loop in all_loops:
        start = parse_timestamp(loop['start'])
        end = parse_timestamp(loop['end'])
        if start and end:
            duration_loops.append((end - start, loop))

    duration_loops.sort(key=lambda x: x[0], reverse=True)

    for i, (delta, loop) in enumerate(duration_loops[:10], 1):
        minutes = delta.total_seconds() / 60
        print(f"\n   {i}. {minutes:.1f} minutes | {loop['assistant_turns']} turns")
        print(f"      Edits: {loop['edits']} | Writes: {loop['writes']} | Bash: {loop['bashes']}")
        if loop['trigger']:
            trigger = loop['trigger'].replace('\n', ' ')[:80]
            print(f"      Trigger: \"{trigger}...\"")

if __name__ == '__main__':
    main()
