extends Node2D
## Feeds the camera position (in pixels) to every layer material below this node.
@export var camera: Node                  # Camera2D or Camera3D
@export var reference_depth := 10.0       # Camera3D only
@export var pixels_per_unit := 1.0        # Camera2D only

var _materials: Array[ShaderMaterial] = []

func _ready() -> void:
	_collect(self)
	if camera is Camera3D:
		var h := get_viewport().get_visible_rect().size.y
		pixels_per_unit = (h * 0.5) / tan(deg_to_rad(camera.fov) * 0.5) / reference_depth

func _collect(node: Node) -> void:
	for child in node.get_children():
		if child is CanvasItem and child.material is ShaderMaterial:
			_materials.append(child.material)
		_collect(child)

func _process(_delta: float) -> void:
	if camera == null:
		return
	var p := Vector2(camera.global_position.x, camera.global_position.y)
	if camera is Camera3D:
		p.y = -p.y  # 3D is y-up, the screen is y-down
	for m in _materials:
		m.set_shader_parameter("camera_position_px", p * pixels_per_unit)
