# Manim Community Stroke Rendering Implementation Guide

## Overview
This document details how the Manim Community library implements stroke rendering with joint handling for bezier curves, as found in their OpenGL renderer implementation.

---

## 1. Data Structure & Stroke Properties

### VMobject Stroke Configuration
Located in `VMobject.__init__()`:

```python
# Key stroke-related attributes
self.stroke_width: float = DEFAULT_STROKE_WIDTH
self.stroke_opacity: float = 1.0
self.stroke_rgba: FloatRGBA_Array  # RGBA color array
self.joint_type: LineJointType = LineJointType.AUTO  # Joint handling type
self.cap_style: CapStyleType = CapStyleType.AUTO
self.background_stroke_width: float = 0
self.background_stroke_rgba: FloatRGBA_Array
```

### LineJointType Enumeration
Supported joint types include:
- `LineJointType.AUTO` - Automatic selection
- `LineJointType.MITER` - Sharp 45-degree joints
- `LineJointType.ROUND` - Circular joints
- `LineJointType.BEVEL` - Beveled corners

### CapStyleType Enumeration
Supported cap styles:
- `CapStyleType.AUTO`
- `CapStyleType.BUTT`
- `CapStyleType.ROUND`
- `CapStyleType.SQUARE`

---

## 2. Stroke Data Preparation

### Key Function: `render_mobject_strokes_with_matrix()`
Located in `vectorized_mobject_rendering.py`

This function prepares stroke geometry for rendering:

```python
def render_mobject_strokes_with_matrix(
    renderer: OpenGLRenderer,
    model_matrix: MatrixMN,
    mobjects: Sequence[OpenGLVMobject],
) -> None:
    # Step 1: Calculate total vertices needed
    total_size = 0
    for submob in mobjects:
        total_size += submob.points.shape[0]

    # Step 2: Pre-allocate arrays for all data
    points = np.empty((total_size, 3))          # 3D positions
    colors = np.empty((total_size, 4))          # RGBA colors
    widths = np.empty(total_size)               # Stroke width per point

    # Step 3: Collect bezier curve points and stroke properties
    write_offset = 0
    for submob in mobjects:
        if not submob.has_points():
            continue
        
        end_offset = write_offset + submob.points.shape[0]
        
        # Collect position data
        points[write_offset:end_offset] = submob.points
        
        # Collect color data (repeat if necessary)
        if submob.stroke_rgba.shape[0] == points[write_offset:end_offset].shape[0]:
            colors[write_offset:end_offset] = submob.stroke_rgba
        else:
            colors[write_offset:end_offset] = np.repeat(
                submob.stroke_rgba,
                submob.points.shape[0],
                axis=0,
            )
        
        # Collect width data (repeat stroke width for all points)
        widths[write_offset:end_offset] = np.repeat(
            submob.stroke_width,
            submob.points.shape[0],
        )
        
        write_offset = end_offset
```

### Stroke Data Structure

The stroke data is organized as a structured numpy array:

```python
stroke_data = np.zeros(
    len(points),
    dtype=[
        ("previous_curve", np.float32, (3, 3)),   # Previous bezier curve (3 points)
        ("current_curve", np.float32, (3, 3)),    # Current bezier curve (3 points)
        # ("next_curve", np.float32, (3, 3)),    # Next curve (optional, commented out)
        ("tile_coordinate", np.float32, (2,)),    # 2D texture coords for tile
        ("in_color", np.float32, (4,)),           # RGBA color
        ("in_width", np.float32),                 # Stroke width
    ],
)

# Fill the arrays
stroke_data["in_color"] = colors
stroke_data["in_width"] = widths

# Convert points to bezier curve tuples
# Each group of 3 points represents: [p0, p1, p2] (control points)
curves = np.reshape(points, (-1, 3, 3))

# Repeat current curve data for each vertex
stroke_data["current_curve"] = np.repeat(curves, 3, axis=0)

# Create duplicated stroke data for two-triangle tiling
stroke_data = np.tile(stroke_data, 2)

# Set tile coordinates (represents position within the quad)
stroke_data["tile_coordinate"] = np.vstack(
    (
        # First triangle of quad (v0, v1, v3)
        np.tile(
            [
                [0.0, 0.0],  # v0
                [0.0, 1.0],  # v1
                [1.0, 1.0],  # v3
            ],
            (len(points) // 3, 1),
        ),
        # Second triangle of quad (v0, v3, v2)
        np.tile(
            [
                [0.0, 0.0],  # v0
                [1.0, 0.0],  # v2
                [1.0, 1.0],  # v3
            ],
            (len(points) // 3, 1),
        ),
    ),
)
```

---

## 3. Bezier Curve to Stroke Geometry Conversion

### Point Organization
The points array contains cubic bezier curve definitions:
- **Every 4 points** define one cubic bezier curve:
  - Point 0: Start anchor
  - Point 1: Handle 1 (control point)
  - Point 2: Handle 2 (control point)
  - Point 3: End anchor

### Conversion to Stroke Quads
```python
# Points are grouped into triples (representing bezier segments)
curves = np.reshape(points, (-1, 3, 3))

# Each point triplet expands into stroke geometry:
# - p0, p1, p2 form a bezier segment
# - Two triangles are created per segment to form a quad
# - The quad width is controlled by stroke_width

# Texture coordinates define position within the stroke quad:
# (0, 0) = left bottom
# (0, 1) = left top
# (1, 0) = right bottom
# (1, 1) = right top
```

### Expanding Points for Quad Rendering
```python
# Each vertex becomes 6 vertices (2 triangles × 3 vertices)
stroke_data = np.tile(stroke_data, 2)  # Double for two triangles

# Triangle 1: (0,0), (0,1), (1,1)
# Triangle 2: (0,0), (1,0), (1,1)
```

---

## 4. Joint Handling (Miter/Bevel/Round)

### Joint Type Storage
```python
# In VMobject
self.joint_type: LineJointType = (
    LineJointType.AUTO if joint_type is None else joint_type
)
```

### Setting Joint Type
```python
# Method in VMobject
def set_joint_type(self, joint_type: LineJointType) -> Self:
    self.joint_type = joint_type
    return self
```

### Joint Calculation Strategy
The current Manim implementation uses:

1. **Tile Coordinate System**: Uses 2D texture coordinates to encode which vertex of the stroke quad is being rendered
2. **Previous/Current Curves**: Passes both the current bezier curve AND the previous one to the shader
3. **Shader-based Calculation**: The actual joint geometry is calculated in the vertex/fragment shader

```python
# Data passed to shader for joint calculation
stroke_data["previous_curve"] = np.repeat(np.roll(curves, 1, axis=0), 3, axis=0)
stroke_data["current_curve"] = np.repeat(curves, 3, axis=0)
# (next_curve calculation commented out)
```

### Key Parameters for Joint Calculation
- **tile_coordinate**: Position within the stroke quad (0,0) to (1,1)
- **current_curve**: Bezier points [p0, p1, p2] for stroke expansion
- **in_width**: Stroke width to determine quad expansion distance
- **in_color**: Color at this vertex

---

## 5. Shader Integration

### Shader Uniforms
```glsl
uniform mat4 u_model_view_matrix;      // Transformation matrix
uniform mat4 u_projection_matrix;       // Projection matrix
uniform vec3 manim_unit_normal;        // Surface normal for 2D rendering
```

### Shader Input Attributes
From the structured array:
```glsl
in vec3 previous_curve[3];    // Previous bezier segment
in vec3 current_curve[3];     // Current bezier segment
in vec2 tile_coordinate;      // Position within stroke quad (0-1)
in vec4 in_color;             // RGBA color
in float in_width;            // Stroke width
```

### Shader Responsibilities
1. **Evaluate Bezier**: Calculate actual point on bezier curve for each vertex
2. **Calculate Normal**: Determine perpendicular direction for stroke expansion
3. **Expand Geometry**: Move vertex outward based on:
   - Stroke width
   - Tile coordinates (which edge of quad)
   - Joint type (affects corner handling)
4. **Apply Transformation**: Apply model-view and projection matrices

---

## 6. Implementation Patterns for Joint Types

### Miter Joint (45-degree sharp corners)
**Approach**: Extend the stroke outward at joints to create sharp angles
```
    |
    |\
----+ \----
    |  \
```

**Calculation**: 
- Find the angle between two bezier segments
- Extend perpendicular distance proportionally: `extension = width / sin(angle/2)`
- Cap maximum extension to prevent excessive overshoots

### Round Joint
**Approach**: Create circular arc at joints
```
    |
    ◡
----+----
    |
```

**Calculation**:
- Sample additional points along the bezier curve at joint boundaries
- Create triangular fan from center point
- Produces smooth transitions

### Bevel Joint
**Approach**: Simple straight cut at joints
```
    |
    /
---+----
    |
```

**Calculation**:
- No additional extension
- Simply connect edge points directly
- Produces clean perpendicular edges

---

## 7. Complete Rendering Pipeline

### Step 1: Data Preparation
```python
# In VMobject
vmobject.points = [a1, h1, h2, a2, a3, h3, h4, a4, ...]  # Bezier points
vmobject.stroke_width = width_value
vmobject.stroke_rgba = color_array
vmobject.joint_type = LineJointType.MITER
```

### Step 2: Stroke Data Assembly
```python
# Called by renderer
render_mobject_strokes_with_matrix(renderer, matrix, [vmobject])
```

### Step 3: GPU Buffer Creation
```python
vbo = renderer.context.buffer(stroke_data.tobytes())
vao = renderer.context.simple_vertex_array(
    shader.shader_program, vbo, *stroke_data.dtype.names
)
```

### Step 4: Rendering
```python
vao.render()  # Draw all stroke quads
```

---

## 8. Important Implementation Details

### Point Count Management
- Manim uses **4 points per cubic bezier curve** by default
- `n_points_per_cubic_curve = 4` in VMobject configuration
- Points are grouped as: `[anchor1, handle1, handle2, anchor2]`

### Stroke Width Handling
```python
def get_stroke_width(self, background: bool = False) -> float:
    if background:
        width = self.background_stroke_width
    else:
        width = self.stroke_width
    if isinstance(width, str):
        width = int(width)
    return max(0.0, width)
```

### Color Array Management
```python
def set_stroke(
    self,
    color: ParsableManimColor = None,
    width: float | None = None,
    opacity: float | None = None,
    background=False,
    family: bool = True,
) -> Self:
    # Update RGBA array
    self.update_rgbas_array("stroke_rgbas", color, opacity)
    if width is not None:
        self.stroke_width = width
```

### Matrix Transformation
```python
# Before rendering, each mobject has a hierarchical_model_matrix
matrix_to_mobject_list = build_matrix_lists(mobject)
for matrix_tuple, mobject_list in matrix_to_mobject_list.items():
    model_matrix = np.array(matrix_tuple).reshape((4, 4))
    render_mobject_strokes_with_matrix(renderer, model_matrix, mobject_list)
```

---

## 9. Key Takeaways for Implementation

### For Converting Bezier to Stroke Geometry:
1. **Group points in triplets** (or quads with handles)
2. **Calculate perpendicular vectors** at each point
3. **Expand outward** by half the stroke width in both directions
4. **Create quads** with 2 triangles per segment
5. **Pass curve data to shader** for evaluation

### For Handling Joints:
1. **Detect curve transitions** at subpath boundaries
2. **Store both current and previous curves** for shader analysis
3. **Calculate corner angles** to determine joint type behavior
4. **Use shader to apply** miter/bevel/round logic
5. **Extend perpendicular distance** at joints based on type

### For Optimal Performance:
1. **Pre-allocate arrays** with exact sizes (no dynamic resizing)
2. **Use structured numpy arrays** for GPU transfer efficiency
3. **Batch similar transforms** together
4. **Repeat data efficiently** using numpy's repeat function
5. **Tile geometry** for quad rendering rather than duplicating

---

## 10. Code Organization

**Key Files:**
- `manim/renderer/vectorized_mobject_rendering.py` - Main stroke rendering logic
- `manim/mobject/types/vectorized_mobject.py` - VMobject stroke properties and methods
- `manim/renderer/shader.py` - Shader compilation and uniform management
- `manim/utils/bezier.py` - Bezier curve utilities

**Shader Files (location varies by renderer):**
- Vertex shaders: Calculate joint positions and expand geometry
- Fragment shaders: Apply colors with potential smoothing

---

## 11. Pseudo-Code: Complete Stroke Rendering Flow

```python
# 1. Setup VMobject with bezier points
vmobject = Circle()
vmobject.set_stroke(color=RED, width=5)
vmobject.joint_type = LineJointType.MITER

# 2. Prepare stroke data
stroke_data = prepare_stroke_data(vmobject)
# Contains:
#   - points: bezier curve points
#   - current_curve: current bezier data
#   - previous_curve: previous bezier data (for joint handling)
#   - tile_coordinate: quad vertex position (0-1)
#   - in_color: stroke color
#   - in_width: stroke width

# 3. Create GPU buffers
vbo = gpu_create_buffer(stroke_data)
vao = gpu_create_vertex_array(vbo, stroke_data.dtype)

# 4. Bind shader and set uniforms
shader = gpu_load_shader("vectorized_mobject_stroke")
shader.set_uniform("u_model_view_matrix", mvp_matrix)
shader.set_uniform("u_projection_matrix", proj_matrix)

# 5. Render
gpu_render(vao)  # Calls vertex shader for each vertex
                 # Evaluates bezier curves in shader
                 # Expands geometry based on joint type
                 # Fragment shader applies final color
```

---

## 12. Advanced: Handling Complex Stroke Scenarios

### Multiple Stroke Widths (Gradient)
```python
# Instead of repeating single width
widths[i:i+n] = gradient_width_array[i:i+n]
```

### Non-Uniform Joint Types
```python
# Store joint type per segment or per curve
# Pass to shader via additional vertex attribute
stroke_data["joint_type"] = calculate_joint_types(curves)
```

### Dashed Strokes
```python
# Use dash offset in tile_coordinate interpretation
# Or apply masking in fragment shader based on curve progress
```

### Textured Strokes
```python
# Expand tile_coordinate to include texture coordinates
# Pass texture samplers to fragment shader
# Sample texture in fragment shader during rendering
```

---

This implementation provides a robust, GPU-accelerated approach to stroke rendering that efficiently handles bezier curve geometry conversion and sophisticated joint handling through shader-based calculations.
