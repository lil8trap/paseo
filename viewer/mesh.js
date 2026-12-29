// The C++ Mesh enum is also the draw order. Each mesh owns one vertex buffer
// and one index buffer shared by both the city and the dynamic instance stream.
const V = {
  add: (a, b) => a.map((x, i) => x + b[i]),
  sub: (a, b) => a.map((x, i) => x - b[i]),
  dot: (a, b) => a.reduce((s, x, i) => s + x * b[i], 0),
  mul: (a, k) => a.map((x) => x * k),
  unit: (a) => a.map((x) => x / (Math.hypot(...a) || 1)),
  cross: ([x, y, z], [a, b, c]) => [y * c - z * b, z * a - x * c, x * b - y * a],
};
function makeMesh(k) {
  const { add, sub, dot, mul, unit, cross } = V,
    vertices = [],
    indices = [];
  function vertex(p, n) {
    vertices.push(...p, ...n);
    return vertices.length / 6 - 1;
  }
  const position = (i) => vertices.slice(i * 6, i * 6 + 3);
  function tri(a, b, c) {
    const p = position(a),
      n = vertices.slice(a * 6 + 3, a * 6 + 6);
    const outward = dot(n, cross(sub(position(b), p), sub(position(c), p))) > 0;
    indices.push(a, outward ? b : c, outward ? c : b);
  }
  function quad(a, b, c, d) {
    tri(a, b, c);
    tri(c, d, a);
  }
  const up = [0, 1, 0];
  if (k === 0 || k === 1) {
    // Bevelled box with 24 vertices. A ribbon joins adjacent box faces.
    const verts = [],
      soft = k === 1;
    for (let axis = 0; axis < 3; axis++) {
      verts.push([]);
      for (let i = 0; i < 8; i++) {
        const sign = [0, 1, 2].map((d) => (i & (1 << d) ? 1 : -1));
        const p = sign.map((s, d) => s * (d === axis || !soft ? 0.5 : 0.397));
        const n = unit(sign.map((s, d) => s * (d === axis ? 1 : soft ? 0.115 : 0)));
        verts[axis].push(vertex(p, n));
      }
      const j = 1 << (axis + 1) % 3,
        l = 1 << (axis + 2) % 3;
      for (const i of [0, 1 << axis]) quad(...[i, i + j, i + j + l, i + l].map((m) => verts[axis][m]));
    }
    if (soft) {
      for (let d = 0; d < 3; d++)
        for (let i = 0; i < 8; ++i)
          if (!(i & (1 << d))) {
            const a = verts[(d + 1) % 3],
              b = verts[(d + 2) % 3],
              j = i + (1 << d);
            quad(a[i], b[i], b[j], a[j]);
          }
      for (let i = 0; i < 8; i++) tri(verts[0][i], verts[1][i], verts[2][i]);
    }
  } else if (k === 2) {
    // Faceted foliage and textured hair silhouettes.
    const ring = (i, j) => {
      const a = (i * Math.PI) / 4 + j * 0.33,
        b = (j * Math.PI) / 4;
      return mul([Math.cos(a) * Math.sin(b), Math.cos(b), Math.sin(a) * Math.sin(b)], 0.53);
    };
    function facet(a, b, c) {
      let n = unit(cross(sub(b, a), sub(c, a)));
      if (dot(a, n) < 0) n = mul(n, -1);
      tri(vertex(a, n), vertex(b, n), vertex(c, n));
    }
    for (let j = 0; j < 4; ++j)
      for (let i = 0; i < 8; i++) {
        const a = ring(i, j),
          b = ring(i + 1, j),
          c = ring(i + 1, j + 1),
          d = ring(i, j + 1);
        if (j > 0) facet(a, b, c);
        if (j < 3) facet(c, d, a);
      }
  } else if (k === 3) {
    const count = 64;
    const top = vertex([0, 0.5, 0], up),
      bottom = vertex([0, -0.5, 0], [0, -1, 0]);
    for (let i = 0; i <= count; i++) {
      let t = (2 * Math.PI * i) / count;
      let n = [Math.cos(t), 0, Math.sin(t)],
        p = [n[0] / 2, 0.5, n[2] / 2],
        q = [p[0], -0.5, p[2]];
      let j = vertex(p, n);
      vertex(q, n);
      vertex(p, up);
      vertex(q, [0, -1, 0]);
      if (i > 0) {
        quad(j, j + 1, j - 3, j - 4);
        tri(top, j + 2, j - 2);
        tri(bottom, j + 3, j - 1);
      }
    }
  } else if (k === 4 || k === 5) {
    for (const p of [
      [-0.5, 0, -0.5],
      [-0.5, 0, 0.5],
      [0.5, 0, 0.5],
      [0.5, 0, -0.5],
    ])
      vertex(p, up);
    quad(0, 1, 2, 3);
  } else {
    // Closed trefoil with a continuous field of cross-section normals.
    function curve(t) {
      return [
        0.76 * (Math.sin(t) + 2 * Math.sin(2 * t)),
        0.79 * (Math.cos(t) - 2 * Math.cos(2 * t)),
        0.86 * Math.sin(3 * t),
      ];
    }
    const N = 192,
      M = 24;
    for (let i = 0; i <= N; i++) {
      const t = (2 * Math.PI * i) / N,
        p = curve(t);
      const v = unit(sub(curve(t + 0.0001), curve(t - 0.0001)));
      const x = unit(cross(v, [0, 0, 1])),
        y = cross(x, v);
      for (let j = 0; j <= M; j++) {
        const a = (j * 2 * Math.PI) / M,
          normal = add(mul(x, Math.cos(a)), mul(y, Math.sin(a)));
        const n = vertex(add(p, mul(normal, 0.311)), normal);
        if (i > 0 && j > 0) quad(n, n - 1, n - M - 2, n - M - 1);
      }
    }
  }
  return { vertices: new Float32Array(vertices), indices: new Uint16Array(indices) };
}
