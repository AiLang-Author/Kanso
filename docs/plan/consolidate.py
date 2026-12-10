#!/usr/bin/env python3
"""Consolidate all agent outputs into master TASK_GRAPH.json and DEPENDENCY_GRAPH.json"""
import json, os, sys
from collections import defaultdict

AGENTS_DIR = '/home/bob/Kanso-Linux-bridge/results/kanso-plan/agents'
OUT_DIR = '/home/bob/Kanso-Linux-bridge/results/kanso-plan'

PREREQ_FIXES = {
    "BUILD-ARM64-COMPILER": "BUILD-008",
}

MILESTONE_ORDER = ["M0","M1","M2","M3","M4","M5","M6","M7","M8","M9","M10","M11","M12"]

def load_agents():
    all_tasks = []
    agent_meta = {}
    for fname in sorted(os.listdir(AGENTS_DIR)):
        if not fname.endswith('.json') or 'agent8' in fname:
            continue
        path = os.path.join(AGENTS_DIR, fname)
        with open(path) as f:
            data = json.load(f)
        agent_name = data.get('agent', fname.replace('.json',''))
        agent_meta[agent_name] = {
            'file': fname,
            'verified_counts': data.get('verified_counts', {}),
        }
        for t in data.get('tasks', []):
            t['agent'] = agent_name
            prereqs = t.get('prerequisites', [])
            t['prerequisites'] = [PREREQ_FIXES.get(p, p) for p in prereqs]
            all_tasks.append(t)
    return all_tasks, agent_meta

def build_task_graph(tasks):
    task_map = {}
    for t in tasks:
        tid = t['id']
        task_map[tid] = {
            'id': tid,
            'agent': t.get('agent', 'unknown'),
            'title': t.get('title', ''),
            'description': t.get('description', ''),
            'milestone': str(t.get('milestone', 'unassigned')),
            'prerequisites': t.get('prerequisites', []),
            'source_paths': t.get('source_paths', []),
            'files_delete': t.get('files_delete', []),
            'files_transform': t.get('files_transform', []),
            'files_manual': t.get('files_manual', []),
            'effort_days': t.get('effort_days', 0),
            'acceptance': t.get('acceptance', ''),
            'rollback': t.get('rollback', 'git revert'),
        }
    return task_map

def build_dependency_graph(task_map):
    nodes = []
    edges = []
    for tid, t in task_map.items():
        nodes.append({
            'id': tid,
            'agent': t['agent'],
            'milestone': t['milestone'],
            'effort_days': t['effort_days'],
            'title': t['title'],
        })
        for prereq in t['prerequisites']:
            if prereq in task_map:
                edges.append({
                    'from': prereq,
                    'to': tid,
                    'type': 'blocks',
                })
    return {'nodes': nodes, 'edges': edges}

def compute_critical_path(task_map):
    earliest_start = {}
    earliest_finish = {}

    def get_ef(tid):
        if tid in earliest_finish:
            return earliest_finish[tid]
        t = task_map.get(tid)
        if not t:
            return 0
        prereqs = t.get('prerequisites', [])
        es = 0
        for p in prereqs:
            es = max(es, get_ef(p))
        earliest_start[tid] = es
        try:
            dur = float(t.get('effort_days', 0))
        except (TypeError, ValueError):
            dur = 0
        ef = es + dur
        earliest_finish[tid] = ef
        return ef

    for tid in task_map:
        get_ef(tid)

    if not earliest_finish:
        return [], 0
    max_ef = max(earliest_finish.values())
    path = []
    for tid, ef in sorted(earliest_finish.items(), key=lambda x: -x[1]):
        t = task_map[tid]
        if abs(ef - max_ef) < 0.01 or (t['prerequisites'] and all(
            earliest_finish.get(p, 0) + float(t.get('effort_days', 0)) >= max_ef - 1
            for p in t['prerequisites']
        )):
            if ef >= max_ef * 0.8:
                path.append(tid)
    return path, max_ef

def build_manifests(tasks):
    delete_files = set()
    transform_files = set()
    manual_files = set()
    retain_files = set()

    for t in tasks:
        for f in t.get('files_delete', []):
            delete_files.add(f)
        for f in t.get('files_transform', []):
            transform_files.add(f)
        for f in t.get('files_manual', []):
            manual_files.add(f)

    transform_files -= delete_files
    manual_files -= delete_files
    manual_files -= transform_files

    return {
        'delete': sorted(delete_files),
        'transform': sorted(transform_files),
        'manual': sorted(manual_files),
    }

def milestone_summary(task_map):
    by_ms = defaultdict(lambda: {'tasks': 0, 'effort_days': 0, 'task_ids': []})
    for tid, t in task_map.items():
        ms = t['milestone']
        by_ms[ms]['tasks'] += 1
        try:
            by_ms[ms]['effort_days'] += float(t.get('effort_days', 0))
        except (TypeError, ValueError):
            pass
        by_ms[ms]['task_ids'].append(tid)
    return dict(by_ms)

def main():
    tasks, agent_meta = load_agents()
    task_map = build_task_graph(tasks)
    dep_graph = build_dependency_graph(task_map)
    critical_path, project_duration = compute_critical_path(task_map)
    manifests = build_manifests(tasks)
    ms_summary = milestone_summary(task_map)

    task_graph = {
        'version': '1.0',
        'generated': '2026-12-05',
        'project': 'kanso-linux-migration',
        'total_tasks': len(task_map),
        'total_effort_days': sum(
            float(t.get('effort_days', 0)) for t in task_map.values()
        ),
        'critical_path_days': project_duration,
        'critical_path_tasks': critical_path[:20],
        'milestones': ms_summary,
        'tasks': task_map,
    }

    dependency_graph = {
        'version': '1.0',
        'generated': '2026-12-05',
        'project': 'kanso-linux-migration',
        'node_count': len(dep_graph['nodes']),
        'edge_count': len(dep_graph['edges']),
        'nodes': dep_graph['nodes'],
        'edges': dep_graph['edges'],
        'agents': list(agent_meta.keys()),
        'milestones': MILESTONE_ORDER,
    }

    with open(os.path.join(OUT_DIR, 'TASK_GRAPH.json'), 'w') as f:
        json.dump(task_graph, f, indent=2, default=str)
    print(f"TASK_GRAPH.json: {len(task_map)} tasks, {task_graph['total_effort_days']:.0f} person-days")

    with open(os.path.join(OUT_DIR, 'DEPENDENCY_GRAPH.json'), 'w') as f:
        json.dump(dependency_graph, f, indent=2, default=str)
    print(f"DEPENDENCY_GRAPH.json: {len(dep_graph['nodes'])} nodes, {len(dep_graph['edges'])} edges")

    with open(os.path.join(OUT_DIR, 'DELETE_MANIFEST.json'), 'w') as f:
        json.dump(manifests['delete'], f, indent=2)
    print(f"DELETE_MANIFEST.json: {len(manifests['delete'])} files")

    with open(os.path.join(OUT_DIR, 'TRANSFORM_MANIFEST.json'), 'w') as f:
        json.dump(manifests['transform'], f, indent=2)
    print(f"TRANSFORM_MANIFEST.json: {len(manifests['transform'])} files")

    with open(os.path.join(OUT_DIR, 'MANUAL_WORK_MANIFEST.json'), 'w') as f:
        json.dump(manifests['manual'], f, indent=2)
    print(f"MANUAL_WORK_MANIFEST.json: {len(manifests['manual'])} files")

    print(f"\nCritical path: {project_duration:.0f} days")
    print(f"Tasks on critical path: {len(critical_path)}")

if __name__ == '__main__':
    main()
