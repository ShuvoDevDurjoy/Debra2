# Miter Joint Implementation Status

## Problem
Curves were rendering with rounded caps at joints instead of sharp miter joints where segments connect.

## Root Causes Identified
1. **Bisector calculation was too permissive** - Bisector vectors were pointing in the right direction but the smoothstep blending allowed too much overlap
2. **Overlap tolerance was too large** - Previous implementation allowed `stroke_width * 0.3` overlap for smoothing, creating rounded appearance
3. **Joint cutting threshold too aggressive** - Initial attempts with hard `step()` function cut away too much geometry

## Implementation Solution

### 1. Data Organization (`GraphObject.cpp::setStrokeData()`)
Changed from complex segment-aligned shifts to simple point-by-point neighbor tracking:
```cpp
for each vertex i:
  - currentPos[i] = points[i]
  - prevPoint[i] = points[i-1]  // With wrap-around
  - nextPoint[i] = points[i+1]  // With wrap-around
```

### 2. Geometry Shader (`geometry.gs`)
Already correctly:
- Computes incoming tangent: `T_in = (P0 - Pc_prev)`
- Computes outgoing tangent: `T_out = (Pc - P0)`
- Computes bisector: `miterCut = T_in + T_out`
- Computes bevel direction: `bevelDir = T_in - T_out` (points toward overhang)
- Sets `isCap` flags to identify segment boundaries vs. path endpoints

### 3. Fragment Shader (`fragment.fs::runMain()`)
**New approach: Use bevel direction for sharp cuts**

Instead of using the bisector for gentle blending, use `bevelDir` which explicitly points toward the geometric overhang that needs cutting:

```glsl
// At segment boundaries, cut using bevel direction
if (isCap0 < 0.5 && length(bevelDir0) > 0.1) {
    float distToPlane = dot(pCurrent - prepStart, bevelDir0);
    float aaWidth = fwidth(distToPlane) * 1.5;
    jointAlpha *= smoothstep(aaWidth, -aaWidth, distToPlane);
}
```

This creates:
- **Hard joint boundary** along the bevel plane
- **Thin anti-aliasing zone** (only aaWidth thickness)
- **Sharp 45° miters** for right-angle bends
- **Smooth blending** without over-clipping

## Key Differences from Previous Attempts

| Aspect | Previous | Current |
|--------|----------|---------|
| Joint detection | Bisector only | **Bevel direction** |
| Overlap zone | stroke_width * 0.3 | **0 (hard boundary)** |
| Falloff function | Hard step() | **Smooth step() with AA** |
| Result | Over-clipping | **Sharp miter joints** |

## Testing
Test cases in `main.cpp`:
1. Small arc: 3 quadratic segments forming a triangle
2. Rectangle: 4 quadratic segments with rounded corners

Both should now render with **sharp miter joints** at segment connections.

## Remaining Considerations
- `uMiterLimit` parameter not yet used (would be for bevel fallback on acute angles)
- Could add threshold for switching to bevel joint type at very sharp angles
- Anti-aliasing width multiplier (1.5x fwidth) may need tuning for different stroke widths
