"""把每个轮廓/连通图转成一条“闭合一笔画”路径（允许走回头路的最短闭合游走）。

算法（无向图的中国邮差 / Route Inspection）：
  1. 把轮廓转为带权无向图：边权 = 折线弧长
  2. 找出所有奇度节点
  3. 奇度节点之间求图上最短路（Dijkstra），用最小权完美匹配两两配对，
     把匹配对之间的最短路径边复制一份（就是需要回头的边）
  4. 在复制后的多重图上用 Hierholzer 算法求欧拉回路
  5. 按遍历方向拼接每条边的点列，得到一条首尾闭合的完整路径

支持两种输入：
  - contours.json（color/ink/layers 模式）：contours 为有序折线/闭合环
  - contours.json（lineart 模式）：优先使用 components（节点 + 边拓扑图）

用法：
  python build_paths.py tuned_out/contours.json -o tuned_out/paths.json
  python build_paths.py lineart_out/contours.json -o lineart_out/paths.json --source components
"""

from __future__ import annotations

import argparse
import heapq
import json
import math
from pathlib import Path

import networkx as nx


class Edge:
    __slots__ = ("u", "v", "closed", "points", "length")

    def __init__(self, u: int, v: int, closed: bool, points: list, length: float):
        self.u = u
        self.v = v
        self.closed = closed
        self.points = points
        self.length = length


def _dist(a, b) -> float:
    return math.hypot(float(a[0]) - float(b[0]), float(a[1]) - float(b[1]))


def _polyline_length(points: list, closed: bool) -> float:
    total = 0.0
    for i in range(len(points) - 1):
        total += _dist(points[i], points[i + 1])
    if closed and len(points) > 1:
        total += _dist(points[-1], points[0])
    return total


def _same_point(a, b, eps: float = 1e-6) -> bool:
    return abs(float(a[0]) - float(b[0])) <= eps and abs(float(a[1]) - float(b[1])) <= eps


def _normalize_points(points: list) -> list:
    return [[p[0], p[1]] for p in points]


def build_contour_graph(contour: dict):
    """一个有序轮廓 -> 图（闭合环=单节点自环；开放折线=两个端点+一条边）。"""
    pts = _normalize_points(contour.get("points", []))
    if not pts:
        return None
    if len(pts) > 1 and _same_point(pts[0], pts[-1]):
        pts = pts[:-1]
    closed = bool(contour.get("closed", False))
    nodes = [[pts[0][0], pts[0][1]]]
    edges = []
    if len(pts) == 1:
        pass
    elif closed:
        edges.append(Edge(0, 0, True, pts, _polyline_length(pts, True)))
    else:
        nodes.append([pts[-1][0], pts[-1][1]])
        edges.append(Edge(0, 1, False, pts, _polyline_length(pts, False)))
    return nodes, edges


def build_component_graph(component: dict):
    """lineart 模式的 component（nodes + edges） -> 图。"""
    src_nodes = component.get("nodes", [])
    if not src_nodes:
        return None
    nodes = [[n["x"], n["y"]] for n in src_nodes]
    edges = []
    for e in component.get("edges", []):
        u = int(e["u"])
        v = int(e["v"])
        closed = bool(e.get("closed", False))
        pts = _normalize_points(e.get("points", []))
        if not pts:
            continue
        if "length" in e and e["length"] is not None:
            length = float(e["length"])
        else:
            length = _polyline_length(pts, closed)
        edges.append(Edge(u, v, closed, pts, length))
    return nodes, edges


def _dijkstra(adj, src: int):
    n = len(adj)
    dist = [math.inf] * n
    parent_node = [-1] * n
    parent_edge = [-1] * n
    dist[src] = 0.0
    pq = [(0.0, src)]
    while pq:
        d, u = heapq.heappop(pq)
        if d > dist[u] + 1e-12:
            continue
        for v, w, ei in adj[u]:
            nd = d + w
            if nd < dist[v] - 1e-12:
                dist[v] = nd
                parent_node[v] = u
                parent_edge[v] = ei
                heapq.heappush(pq, (nd, v))
    return dist, parent_node, parent_edge


def _match_odd_nodes(odd_nodes, dist_map):
    """最小权完美匹配，返回 [(u, v), ...]（真实节点 id）。"""
    k = len(odd_nodes)
    if k == 0:
        return []
    if k == 2:
        return [(odd_nodes[0], odd_nodes[1])]

    G = nx.Graph()
    for i in range(k):
        G.add_node(i)
    max_w = 0.0
    for i in range(k):
        u = odd_nodes[i]
        for j in range(i + 1, k):
            v = odd_nodes[j]
            d = dist_map[u][0][v]
            if math.isinf(d):
                raise ValueError("图不连通，无法构造闭合一笔画")
            G.add_edge(i, j, weight=d)
            max_w = max(max_w, d)

    matching = nx.min_weight_matching(G, weight="weight")
    covered = set()
    for a, b in matching:
        covered.add(a)
        covered.add(b)
    if len(covered) != k:
        # 理论上完全图最小权匹配就是完美匹配，这里做一个保险回退
        C = max_w + 1.0
        G2 = nx.Graph()
        for i in range(k):
            G2.add_node(i)
        for i in range(k):
            for j in range(i + 1, k):
                G2.add_edge(i, j, weight=C - G[i][j]["weight"])
        matching = nx.max_weight_matching(G2, maxcardinality=True, weight="weight")

    result = []
    for a, b in matching:
        result.append((odd_nodes[a], odd_nodes[b]))
    return result


def solve_closed_route(nodes: list, edges: list[Edge]):
    """求经过所有边至少一次的最短闭合游走。返回 (points, stats)。"""
    if not nodes:
        return [], {"closed": True, "original_length": 0.0,
                    "retraced_length": 0.0, "total_length": 0.0, "odd_vertices": 0}
    n = len(nodes)
    if not edges:
        return [[nodes[0][0], nodes[0][1]]], {
            "closed": True, "original_length": 0.0,
            "retraced_length": 0.0, "total_length": 0.0, "odd_vertices": 0}

    deg = [0] * n
    for e in edges:
        if e.closed and e.u == e.v:
            deg[e.u] += 2
        else:
            deg[e.u] += 1
            deg[e.v] += 1
    odd_nodes = [i for i in range(n) if deg[i] % 2 == 1]
    multiplicity = [1] * len(edges)

    if odd_nodes:
        # 最短路用的邻接表（自环不参与最短路）
        adj = [[] for _ in range(n)]
        for ei, e in enumerate(edges):
            if e.u == e.v:
                continue
            adj[e.u].append((e.v, e.length, ei))
            adj[e.v].append((e.u, e.length, ei))

        dist_map = {}
        for u in odd_nodes:
            dist_map[u] = _dijkstra(adj, u)

        pairs = _match_odd_nodes(odd_nodes, dist_map)
        for u, v in pairs:
            dist, parent_node, parent_edge = dist_map[u]
            if math.isinf(dist[v]):
                raise ValueError("图不连通，无法回补奇点")
            cur = v
            guard = 0
            while cur != u:
                guard += 1
                if guard > n + 1:
                    raise ValueError("最短路回溯失败")
                ei = parent_edge[cur]
                if ei < 0:
                    raise ValueError("最短路回溯失败：缺少父边")
                multiplicity[ei] += 1
                cur = parent_node[cur]

    original_length = sum(e.length for e in edges)
    retraced_length = sum((multiplicity[i] - 1) * edges[i].length
                          for i in range(len(edges)))

    # 建立边副本（多重图）
    inst_edges = []
    adj_inst = [[] for _ in range(n)]
    for ei, e in enumerate(edges):
        for _ in range(multiplicity[ei]):
            iid = len(inst_edges)
            inst_edges.append(ei)
            if e.closed and e.u == e.v:
                adj_inst[e.u].append(iid)
            else:
                adj_inst[e.u].append(iid)
                adj_inst[e.v].append(iid)

    used = [False] * len(inst_edges)
    ptr = [0] * n
    candidates = [i for i in range(n) if adj_inst[i]]
    start = min(candidates, key=lambda i: (float(nodes[i][0]), float(nodes[i][1])))

    # Hierholzer 求欧拉回路
    vertex_stack = [start]
    edge_stack = []
    circuit = []
    while vertex_stack:
        v = vertex_stack[-1]
        while ptr[v] < len(adj_inst[v]) and used[adj_inst[v][ptr[v]]]:
            ptr[v] += 1
        if ptr[v] < len(adj_inst[v]):
            iid = adj_inst[v][ptr[v]]
            ptr[v] += 1
            used[iid] = True
            e = edges[inst_edges[iid]]
            if e.closed and e.u == e.v:
                nxt = v
            else:
                nxt = e.v if e.u == v else e.u
            vertex_stack.append(nxt)
            edge_stack.append(iid)
        else:
            vertex_stack.pop()
            if edge_stack:
                circuit.append(edge_stack.pop())
    circuit.reverse()

    if len(circuit) != len(inst_edges) or not all(used):
        raise ValueError(f"欧拉回路失败：经过 {len(circuit)}/{len(inst_edges)} 条边副本")

    # 按遍历顺序拼接点列
    path_points = [[nodes[start][0], nodes[start][1]]]
    cur = start
    for iid in circuit:
        e = edges[inst_edges[iid]]
        if e.closed and e.u == e.v:
            seq = e.points[1:] + e.points[:1]
            for p in seq:
                if not _same_point(path_points[-1], p):
                    path_points.append([p[0], p[1]])
            cur = e.u
        elif e.u == cur:
            for p in e.points[1:]:
                if not _same_point(path_points[-1], p):
                    path_points.append([p[0], p[1]])
            cur = e.v
        else:
            for p in reversed(e.points[:-1]):
                if not _same_point(path_points[-1], p):
                    path_points.append([p[0], p[1]])
            cur = e.u

    if len(path_points) > 1 and _same_point(path_points[0], path_points[-1]):
        path_points.pop()

    total_length = _polyline_length(path_points, True)
    stats = {
        "closed": True,
        "original_length": round(original_length, 4),
        "retraced_length": round(retraced_length, 4),
        "total_length": round(total_length, 4),
        "expected_total_length": round(original_length + retraced_length, 4),
        "odd_vertices": len(odd_nodes),
    }
    return path_points, stats


def build_paths(data: dict, source_mode: str = "auto"):
    has_components = bool(data.get("components"))
    mode = source_mode
    if mode == "auto":
        mode = "components" if has_components else "contours"

    paths = []
    if mode == "components":
        for comp in data.get("components", []):
            graph = build_component_graph(comp)
            if graph is None:
                continue
            nodes, edges = graph
            points, stats = solve_closed_route(nodes, edges)
            paths.append({
                "id": len(paths),
                "source": "component",
                "source_id": comp.get("id", len(paths)),
                "closed": stats["closed"],
                "point_count": len(points),
                "original_length": stats["original_length"],
                "retraced_length": stats["retraced_length"],
                "total_length": stats["total_length"],
                "expected_total_length": stats["expected_total_length"],
                "odd_vertices": stats["odd_vertices"],
                "points": points,
            })
    else:
        for ci, contour in enumerate(data.get("contours", [])):
            graph = build_contour_graph(contour)
            if graph is None:
                continue
            nodes, edges = graph
            points, stats = solve_closed_route(nodes, edges)
            item = {
                "id": len(paths),
                "source": "contour",
                "source_id": contour.get("id", ci),
                "closed": stats["closed"],
                "point_count": len(points),
                "original_length": stats["original_length"],
                "retraced_length": stats["retraced_length"],
                "total_length": stats["total_length"],
                "expected_total_length": stats["expected_total_length"],
                "odd_vertices": stats["odd_vertices"],
                "points": points,
            }
            if "layer" in contour:
                item["layer"] = contour["layer"]
            paths.append(item)

    return {
        "source_file": data.get("source"),
        "width": data.get("width"),
        "height": data.get("height"),
        "input_mode": mode,
        "input_params": data.get("params"),
        "path_count": len(paths),
        "paths": paths,
    }


def main() -> None:
    ap = argparse.ArgumentParser(description="轮廓 -> 闭合一笔画最短路径")
    ap.add_argument("input", type=Path, nargs="?",
                    default=Path(__file__).resolve().parent / "tuned_out" / "contours.json")
    ap.add_argument("-o", "--output", type=Path, default=None,
                    help="输出 paths.json（默认与输入同目录）")
    ap.add_argument("--source", choices=["auto", "contours", "components"], default="auto",
                    help="auto：有 components 用 components，否则用 contours")
    args = ap.parse_args()

    in_path = args.input.resolve()
    out_path = args.output.resolve() if args.output else in_path.parent / "paths.json"
    data = json.loads(in_path.read_text(encoding="utf-8"))
    result = build_paths(data, args.source)

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(result, ensure_ascii=False), encoding="utf-8")

    paths = result["paths"]
    total_orig = sum(p["original_length"] for p in paths)
    total_retraced = sum(p["retraced_length"] for p in paths)
    total_all = sum(p["total_length"] for p in paths)
    retraced_count = sum(1 for p in paths if p["retraced_length"] > 1e-9)
    odd_total = sum(p["odd_vertices"] for p in paths)
    total_points = sum(p["point_count"] for p in paths)

    print(f"input: {in_path} (mode={result['input_mode']})")
    print(f"paths: {len(paths)}")
    print(f"total points: {total_points}")
    print(f"length: original={total_orig:.1f}, retraced={total_retraced:.1f}, "
          f"total={total_all:.1f}")
    print(f"paths with retrace: {retraced_count} (odd vertices total: {odd_total})")
    for p in paths[:5]:
        print(f"  #{p['id']} src={p['source']}:{p['source_id']} "
              f"points={p['point_count']} len={p['total_length']:.1f} "
              f"retraced={p['retraced_length']:.1f} odd={p['odd_vertices']}")
    if len(paths) > 5:
        print(f"  ... and {len(paths) - 5} more")
    print(f"output: {out_path}")


if __name__ == "__main__":
    main()
