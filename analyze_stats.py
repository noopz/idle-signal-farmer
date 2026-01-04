#!/usr/bin/env python3
"""
Analyze Claude Code session stats:
- Subagent invocations
- Longest autonomous loops (assistant turns without user input)
- Tool usage patterns
"""

import json
from pathlib import Path
from datetime import datetime
from collections import Counter, defaultdict

def parse_timestamp(ts):
    """Parse ISO timestamp."""
    if not ts:
        return None
    try:
        return datetime.fromisoformat(ts.replace('Z', '+00:00'))
    except:
        return None

def extract_tool_uses(message):
    """Extract tool uses from assistant message."""
    tools = []
    if not message:
        return tools

    content = message.get('content', [])
    if isinstance(content, list):
        for item in content:
            if isinstance(item, dict) and item.get('type') == 'tool_use':
                tool_name = item.get('name', 'unknown')
                tool_input = item.get('input', {})
                tools.append({
                    'name': tool_name,
                    'input': tool_input
                })
    return tools

def is_subagent_call(tool):
    """Check if tool call is a subagent invocation."""
    if tool['name'] == 'Task':
        return True
    # Check for orchestrate or other agent patterns
    if 'subagent' in str(tool.get('input', {})).lower():
        return True
    return False

def get_subagent_type(tool):
    """Extract subagent type from Task tool call."""
    if tool['name'] == 'Task':
        input_data = tool.get('input', {})
        return input_data.get('subagent_type', input_data.get('description', 'unknown'))
    return 'unknown'

def analyze_session(filepath):
    """Analyze a single session file."""
    stats = {
        'subagent_calls': [],
        'tool_counts': Counter(),
        'autonomous_loops': [],  # (start_ts, end_ts, assistant_turns, tools_used)
        'total_messages': 0,
        'user_messages': 0,
        'assistant_messages': 0,
    }

    messages = []
    with open(filepath, 'r') as f:
        for line in f:
            try:
                entry = json.loads(line.strip())
                messages.append(entry)
            except json.JSONDecodeError:
                continue

    # Track autonomous loops
    current_loop_start = None
    current_loop_turns = 0
    current_loop_tools = []

    for entry in messages:
        msg_type = entry.get('type')
        timestamp = entry.get('timestamp')

        stats['total_messages'] += 1

        if msg_type == 'user':
            stats['user_messages'] += 1

            # End current autonomous loop if exists
            if current_loop_turns > 0:
                stats['autonomous_loops'].append({
                    'start': current_loop_start,
                    'end': timestamp,
                    'turns': current_loop_turns,
                    'tools': current_loop_tools.copy()
                })

            current_loop_start = None
            current_loop_turns = 0
            current_loop_tools = []

        elif msg_type == 'assistant':
            stats['assistant_messages'] += 1

            # Start or continue autonomous loop
            if current_loop_start is None:
                current_loop_start = timestamp
            current_loop_turns += 1

            # Extract tool uses
            tools = extract_tool_uses(entry.get('message'))
            for tool in tools:
                tool_name = tool['name']
                stats['tool_counts'][tool_name] += 1
                current_loop_tools.append(tool_name)

                # Check for subagent calls
                if is_subagent_call(tool):
                    stats['subagent_calls'].append({
                        'timestamp': timestamp,
                        'type': get_subagent_type(tool),
                        'tool': tool
                    })

    return stats

def format_duration(start_ts, end_ts):
    """Calculate duration between timestamps."""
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
    return "unknown"

def main():
    session_dir = Path('Path.home() / '.claude' / 'projects' / 'ble-pokemon'')

    # Process all main sessions
    session_files = [f for f in session_dir.glob('*.jsonl') if 'agent' not in f.name]

    all_subagent_calls = []
    all_autonomous_loops = []
    total_tool_counts = Counter()
    total_stats = {
        'total_messages': 0,
        'user_messages': 0,
        'assistant_messages': 0,
    }

    print("Analyzing sessions...")
    for sf in sorted(session_files, key=lambda f: f.stat().st_mtime):
        stats = analyze_session(sf)
        all_subagent_calls.extend(stats['subagent_calls'])
        all_autonomous_loops.extend(stats['autonomous_loops'])
        total_tool_counts.update(stats['tool_counts'])
        total_stats['total_messages'] += stats['total_messages']
        total_stats['user_messages'] += stats['user_messages']
        total_stats['assistant_messages'] += stats['assistant_messages']

    print("\n" + "="*80)
    print("PROJECT STATISTICS")
    print("="*80)

    print(f"\n📊 OVERALL STATS")
    print(f"   Total messages: {total_stats['total_messages']}")
    print(f"   User messages: {total_stats['user_messages']}")
    print(f"   Assistant messages: {total_stats['assistant_messages']}")
    print(f"   Ratio (assistant:user): {total_stats['assistant_messages']/max(1,total_stats['user_messages']):.1f}:1")

    print(f"\n🤖 SUBAGENT INVOCATIONS: {len(all_subagent_calls)}")

    # Group subagent calls by type
    subagent_types = Counter()
    for call in all_subagent_calls:
        subagent_types[call['type']] += 1

    print("\n   By type:")
    for agent_type, count in subagent_types.most_common(20):
        print(f"   - {agent_type}: {count}")

    print(f"\n🔧 TOP TOOLS USED:")
    for tool, count in total_tool_counts.most_common(15):
        print(f"   - {tool}: {count}")

    # Find longest autonomous loops (by turn count)
    print(f"\n🔄 TOP 10 LONGEST AUTONOMOUS LOOPS (by assistant turns):")
    sorted_loops = sorted(all_autonomous_loops, key=lambda x: x['turns'], reverse=True)

    for i, loop in enumerate(sorted_loops[:10], 1):
        duration = format_duration(loop['start'], loop['end'])
        tool_summary = Counter(loop['tools']).most_common(3)
        tool_str = ', '.join(f"{t}({c})" for t, c in tool_summary)
        print(f"\n   {i}. {loop['turns']} turns ({duration})")
        print(f"      Tools: {tool_str}")
        if loop['start']:
            print(f"      Started: {loop['start'][:19]}")

    # Find loops with most tool calls
    print(f"\n⚡ TOP 5 LOOPS BY TOOL CALLS:")
    sorted_by_tools = sorted(all_autonomous_loops, key=lambda x: len(x['tools']), reverse=True)

    for i, loop in enumerate(sorted_by_tools[:5], 1):
        duration = format_duration(loop['start'], loop['end'])
        print(f"\n   {i}. {len(loop['tools'])} tool calls in {loop['turns']} turns ({duration})")
        tool_summary = Counter(loop['tools']).most_common(5)
        for t, c in tool_summary:
            print(f"      - {t}: {c}")

if __name__ == '__main__':
    main()
