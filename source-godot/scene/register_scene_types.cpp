/**************************************************************************/
/*  register_scene_types.cpp                                              */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "register_scene_types.h"

#include "core/config/project_settings.h"
#include "core/object/class_db.h"
#include "core/os/os.h"
#include "scene/animation/animation_blend_space_1d.h"
#include "scene/animation/animation_blend_space_2d.h"
#include "scene/animation/animation_blend_tree.h"
#include "scene/animation/animation_mixer.h"
#include "scene/animation/animation_node_state_machine.h"
#include "scene/animation/animation_player.h"
#include "scene/animation/animation_tree.h"
#include "scene/animation/tween.h"
#include "scene/audio/audio_stream_player.h"
#include "scene/debugger/scene_debugger.h"
#include "scene/gui/aspect_ratio_container.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/center_container.h"
#include "scene/gui/check_box.h"
#include "scene/gui/check_button.h"
#include "scene/gui/code_edit.h"
#include "scene/gui/color_picker.h"
#include "scene/gui/color_rect.h"
#include "scene/gui/control.h"
#include "scene/gui/dialogs.h"
#include "scene/gui/file_dialog.h"
#include "scene/gui/flow_container.h"
#include "scene/gui/graph_edit.h"
#include "scene/gui/graph_frame.h"
#include "scene/gui/graph_node.h"
#include "scene/gui/grid_container.h"
#include "scene/gui/item_list.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/link_button.h"
#include "scene/gui/margin_container.h"
#include "scene/gui/menu_bar.h"
#include "scene/gui/menu_button.h"
#include "scene/gui/nine_patch_rect.h"
#include "scene/gui/option_button.h"
#include "scene/gui/panel.h"
#include "scene/gui/panel_container.h"
#include "scene/gui/popup_menu.h"
#include "scene/gui/progress_bar.h"
#include "scene/gui/reference_rect.h"
#include "scene/gui/rich_text_effect.h"
#include "scene/gui/rich_text_label.h"
#include "scene/gui/scroll_bar.h"
#include "scene/gui/scroll_container.h"
#include "scene/gui/separator.h"
#include "scene/gui/slider.h"
#include "scene/gui/spin_box.h"
#include "scene/gui/split_container.h"
#include "scene/gui/subviewport_container.h"
#include "scene/gui/tab_bar.h"
#include "scene/gui/tab_container.h"
#include "scene/gui/text_edit.h"
#include "scene/gui/texture_button.h"
#include "scene/gui/texture_progress_bar.h"
#include "scene/gui/texture_rect.h"
#include "scene/gui/tree.h"
#include "scene/gui/video_stream_player.h"
#include "scene/main/canvas_item.h"
#include "scene/main/canvas_layer.h"
#include "scene/main/http_request.h"
#include "scene/main/instance_placeholder.h"
#include "scene/main/missing_node.h"
#include "scene/main/multiplayer_api.h"
#include "scene/main/resource_preloader.h"
#include "scene/main/scene_tree.h"
#include "scene/main/shader_globals_override.h"
#include "scene/main/status_indicator.h"
#include "scene/main/timer.h"
#include "scene/main/viewport.h"
#include "scene/main/window.h"
#include "scene/resources/animated_texture.h"
#include "scene/resources/animation_library.h"
#include "scene/resources/atlas_texture.h"
#include "scene/resources/audio_stream_polyphonic.h"
#include "scene/resources/audio_stream_wav.h"
#include "scene/resources/bit_map.h"
#include "scene/resources/bone_map.h"
#include "scene/resources/camera_attributes.h"
#include "scene/resources/camera_texture.h"
#include "scene/resources/compositor.h"
#include "scene/resources/compressed_texture.h"
#include "scene/resources/curve_texture.h"
#include "scene/resources/environment.h"
#include "scene/resources/font.h"
#include "scene/resources/gradient.h"
#include "scene/resources/gradient_texture.h"
#include "scene/resources/image_texture.h"
#include "scene/resources/immediate_mesh.h"
#include "scene/resources/label_settings.h"
#include "scene/resources/material.h"
#include "scene/resources/mesh_data_tool.h"
#include "scene/resources/mesh_texture.h"
#include "scene/resources/multimesh.h"
#include "scene/resources/navigation_mesh.h"
#include "scene/resources/packed_scene.h"
#include "scene/resources/particle_process_material.h"
#include "scene/resources/physics_material.h"
#include "scene/resources/placeholder_textures.h"
#include "scene/resources/portable_compressed_texture.h"
#include "scene/resources/resource_format_text.h"
#include "scene/resources/shader_include.h"
#include "scene/resources/skeleton_profile.h"
#include "scene/resources/sky.h"
#include "scene/resources/style_box.h"
#include "scene/resources/style_box_flat.h"
#include "scene/resources/style_box_line.h"
#include "scene/resources/style_box_texture.h"
#include "scene/resources/surface_tool.h"
#include "scene/resources/syntax_highlighter.h"
#include "scene/resources/text_file.h"
#include "scene/resources/text_line.h"
#include "scene/resources/text_paragraph.h"
#include "scene/resources/texture.h"
#include "scene/resources/texture_rd.h"
#include "scene/resources/theme.h"
#include "scene/resources/video_stream.h"
#include "scene/resources/visual_shader.h"
#include "scene/resources/visual_shader_nodes.h"
#include "scene/resources/visual_shader_particle_nodes.h"
#include "scene/resources/visual_shader_sdf_nodes.h"
#include "scene/resources/world_2d.h"
#include "scene/theme/theme_db.h"

// 2D
#include "scene/2d/animated_sprite_2d.h"
#include "scene/2d/audio_listener_2d.h"
#include "scene/2d/audio_stream_player_2d.h"
#include "scene/2d/back_buffer_copy.h"
#include "scene/2d/camera_2d.h"
#include "scene/2d/canvas_group.h"
#include "scene/2d/canvas_modulate.h"
#include "scene/2d/cpu_particles_2d.h"
#include "scene/2d/gpu_particles_2d.h"
#include "scene/2d/light_2d.h"
#include "scene/2d/light_occluder_2d.h"
#include "scene/2d/line_2d.h"
#include "scene/2d/marker_2d.h"
#include "scene/2d/mesh_instance_2d.h"
#include "scene/2d/multimesh_instance_2d.h"
#include "scene/2d/navigation_agent_2d.h"
#include "scene/2d/navigation_link_2d.h"
#include "scene/2d/navigation_obstacle_2d.h"
#include "scene/2d/navigation_region_2d.h"
#include "scene/2d/parallax_2d.h"
#include "scene/2d/parallax_background.h"
#include "scene/2d/parallax_layer.h"
#include "scene/2d/path_2d.h"
#include "scene/2d/physics/animatable_body_2d.h"
#include "scene/2d/physics/area_2d.h"
#include "scene/2d/physics/character_body_2d.h"
#include "scene/2d/physics/collision_polygon_2d.h"
#include "scene/2d/physics/collision_shape_2d.h"
#include "scene/2d/physics/joints/damped_spring_joint_2d.h"
#include "scene/2d/physics/joints/groove_joint_2d.h"
#include "scene/2d/physics/joints/joint_2d.h"
#include "scene/2d/physics/joints/pin_joint_2d.h"
#include "scene/2d/physics/kinematic_collision_2d.h"
#include "scene/2d/physics/physical_bone_2d.h"
#include "scene/2d/physics/physics_body_2d.h"
#include "scene/2d/physics/ray_cast_2d.h"
#include "scene/2d/physics/rigid_body_2d.h"
#include "scene/2d/physics/shape_cast_2d.h"
#include "scene/2d/physics/static_body_2d.h"
#include "scene/2d/polygon_2d.h"
#include "scene/2d/remote_transform_2d.h"
#include "scene/2d/skeleton_2d.h"
#include "scene/2d/sprite_2d.h"
#include "scene/2d/tile_map.h"
#include "scene/2d/tile_map_layer.h"
#include "scene/2d/touch_screen_button.h"
#include "scene/2d/visible_on_screen_notifier_2d.h"
#include "scene/resources/2d/capsule_shape_2d.h"
#include "scene/resources/2d/circle_shape_2d.h"
#include "scene/resources/2d/concave_polygon_shape_2d.h"
#include "scene/resources/2d/convex_polygon_shape_2d.h"
#include "scene/resources/2d/navigation_mesh_source_geometry_data_2d.h"
#include "scene/resources/2d/navigation_polygon.h"
#include "scene/resources/2d/polygon_path_finder.h"
#include "scene/resources/2d/rectangle_shape_2d.h"
#include "scene/resources/2d/segment_shape_2d.h"
#include "scene/resources/2d/separation_ray_shape_2d.h"
#include "scene/resources/2d/skeleton/skeleton_modification_2d.h"
#include "scene/resources/2d/skeleton/skeleton_modification_2d_ccdik.h"
#include "scene/resources/2d/skeleton/skeleton_modification_2d_fabrik.h"
#include "scene/resources/2d/skeleton/skeleton_modification_2d_jiggle.h"
#include "scene/resources/2d/skeleton/skeleton_modification_2d_lookat.h"
#include "scene/resources/2d/skeleton/skeleton_modification_2d_physicalbones.h"
#include "scene/resources/2d/skeleton/skeleton_modification_2d_stackholder.h"
#include "scene/resources/2d/skeleton/skeleton_modification_2d_twoboneik.h"
#include "scene/resources/2d/skeleton/skeleton_modification_stack_2d.h"
#include "scene/resources/2d/tile_set.h"
#include "scene/resources/2d/world_boundary_shape_2d.h"

#ifndef _3D_DISABLED
#include "scene/3d/audio_listener_3d.h"
#include "scene/3d/audio_stream_player_3d.h"
#include "scene/3d/bone_attachment_3d.h"
#include "scene/3d/camera_3d.h"
#include "scene/3d/cpu_particles_3d.h"
#include "scene/3d/decal.h"
#include "scene/3d/fog_volume.h"
#include "scene/3d/gpu_particles_3d.h"
#include "scene/3d/gpu_particles_collision_3d.h"
#include "scene/3d/importer_mesh_instance_3d.h"
#include "scene/3d/label_3d.h"
#include "scene/3d/light_3d.h"
#include "scene/3d/lightmap_gi.h"
#include "scene/3d/lightmap_probe.h"
#include "scene/3d/marker_3d.h"
#include "scene/3d/mesh_instance_3d.h"
#include "scene/3d/multimesh_instance_3d.h"
#include "scene/3d/navigation_agent_3d.h"
#include "scene/3d/navigation_link_3d.h"
#include "scene/3d/navigation_obstacle_3d.h"
#include "scene/3d/navigation_region_3d.h"
#include "scene/3d/node_3d.h"
#include "scene/3d/occluder_instance_3d.h"
#include "scene/3d/path_3d.h"
#include "scene/3d/physical_bone_simulator_3d.h"
#include "scene/3d/physics/animatable_body_3d.h"
#include "scene/3d/physics/area_3d.h"
#include "scene/3d/physics/character_body_3d.h"
#include "scene/3d/physics/collision_polygon_3d.h"
#include "scene/3d/physics/collision_shape_3d.h"
#include "scene/3d/physics/joints/cone_twist_joint_3d.h"
#include "scene/3d/physics/joints/generic_6dof_joint_3d.h"
#include "scene/3d/physics/joints/hinge_joint_3d.h"
#include "scene/3d/physics/joints/joint_3d.h"
#include "scene/3d/physics/joints/pin_joint_3d.h"
#include "scene/3d/physics/joints/slider_joint_3d.h"
#include "scene/3d/physics/kinematic_collision_3d.h"
#include "scene/3d/physics/physical_bone_3d.h"
#include "scene/3d/physics/physics_body_3d.h"
#include "scene/3d/physics/ray_cast_3d.h"
#include "scene/3d/physics/rigid_body_3d.h"
#include "scene/3d/physics/shape_cast_3d.h"
#include "scene/3d/physics/spring_arm_3d.h"
#include "scene/3d/physics/static_body_3d.h"
#include "scene/3d/physics/vehicle_body_3d.h"
#include "scene/3d/reflection_probe.h"
#include "scene/3d/remote_transform_3d.h"
#include "scene/3d/skeleton_3d.h"
#include "scene/3d/skeleton_ik_3d.h"
#include "scene/3d/skeleton_modifier_3d.h"
#include "scene/3d/soft_body_3d.h"
#include "scene/3d/sprite_3d.h"
#include "scene/3d/visible_on_screen_notifier_3d.h"
#include "scene/3d/voxel_gi.h"
#include "scene/3d/world_environment.h"
#include "scene/3d/xr_body_modifier_3d.h"
#include "scene/3d/xr_face_modifier_3d.h"
#include "scene/3d/xr_hand_modifier_3d.h"
#include "scene/3d/xr_nodes.h"
#include "scene/animation/root_motion_view.h"
#include "scene/resources/3d/box_shape_3d.h"
#include "scene/resources/3d/capsule_shape_3d.h"
#include "scene/resources/3d/concave_polygon_shape_3d.h"
#include "scene/resources/3d/convex_polygon_shape_3d.h"
#include "scene/resources/3d/cylinder_shape_3d.h"
#include "scene/resources/3d/fog_material.h"
#include "scene/resources/3d/height_map_shape_3d.h"
#include "scene/resources/3d/importer_mesh.h"
#include "scene/resources/3d/mesh_library.h"
#include "scene/resources/3d/navigation_mesh_source_geometry_data_3d.h"
#include "scene/resources/3d/primitive_meshes.h"
#include "scene/resources/3d/separation_ray_shape_3d.h"
#include "scene/resources/3d/sky_material.h"
#include "scene/resources/3d/sphere_shape_3d.h"
#include "scene/resources/3d/world_3d.h"
#include "scene/resources/3d/world_boundary_shape_3d.h"
#endif // _3D_DISABLED

static Ref<ResourceFormatSaverText> resource_saver_text;
static Ref<ResourceFormatLoaderText> resource_loader_text;

static Ref<ResourceFormatLoaderCompressedTexture2D> resource_loader_stream_texture;
static Ref<ResourceFormatLoaderCompressedTextureLayered> resource_loader_texture_layered;
static Ref<ResourceFormatLoaderCompressedTexture3D> resource_loader_texture_3d;

static Ref<ResourceFormatSaverShader> resource_saver_shader;
static Ref<ResourceFormatLoaderShader> resource_loader_shader;

static Ref<ResourceFormatSaverShaderInclude> resource_saver_shader_include;
static Ref<ResourceFormatLoaderShaderInclude> resource_loader_shader_include;

void register_scene_types() {
	OS::get_singleton()->benchmark_begin_measure("Scene", "Register Types");

	SceneStringNames::create();

	OS::get_singleton()->yield(); // may take time to init

	Node::init_node_hrcr();

	resource_loader_stream_texture.instantiate();
	ResourceLoader::add_resource_format_loader(resource_loader_stream_texture);

	resource_loader_texture_layered.instantiate();
	ResourceLoader::add_resource_format_loader(resource_loader_texture_layered);

	resource_loader_texture_3d.instantiate();
	ResourceLoader::add_resource_format_loader(resource_loader_texture_3d);

	resource_saver_text.instantiate();
	ResourceSaver::add_resource_format_saver(resource_saver_text, true);

	resource_loader_text.instantiate();
	ResourceLoader::add_resource_format_loader(resource_loader_text, true);

	resource_saver_shader.instantiate();
	ResourceSaver::add_resource_format_saver(resource_saver_shader, true);

	resource_loader_shader.instantiate();
	ResourceLoader::add_resource_format_loader(resource_loader_shader, true);

	resource_saver_shader_include.instantiate();
	ResourceSaver::add_resource_format_saver(resource_saver_shader_include, true);

	resource_loader_shader_include.instantiate();
	ResourceLoader::add_resource_format_loader(resource_loader_shader_include, true);

	OS::get_singleton()->yield(); // may take time to init

	PMREGISTER_CLASS(Object);

	PMREGISTER_CLASS(Node);
	PMREGISTER_VIRTUAL_CLASS(MissingNode);
	PMREGISTER_ABSTRACT_CLASS(InstancePlaceholder);

	PMREGISTER_ABSTRACT_CLASS(Viewport);
	PMREGISTER_CLASS(SubViewport);
	PMREGISTER_CLASS(ViewportTexture);

	PMREGISTER_VIRTUAL_CLASS(CompositorEffect);

	PMREGISTER_ABSTRACT_CLASS(MultiplayerPeer);
	PMREGISTER_CLASS(MultiplayerPeerExtension);
	PMREGISTER_ABSTRACT_CLASS(MultiplayerAPI);
	PMREGISTER_CLASS(MultiplayerAPIExtension);

	PMREGISTER_CLASS(HTTPRequest);
	PMREGISTER_CLASS(Timer);
	PMREGISTER_CLASS(CanvasLayer);
	PMREGISTER_CLASS(CanvasModulate);
	PMREGISTER_CLASS(ResourcePreloader);
	PMREGISTER_CLASS(Window);

	PMREGISTER_CLASS(StatusIndicator);

	/* REGISTER GUI */

	PMREGISTER_CLASS(ButtonGroup);
	PMREGISTER_VIRTUAL_CLASS(BaseButton);

	OS::get_singleton()->yield(); // may take time to init

	PMREGISTER_CLASS(Control);
	PMREGISTER_CLASS(Button);
	PMREGISTER_CLASS(Label);
	PMREGISTER_ABSTRACT_CLASS(ScrollBar);
	PMREGISTER_CLASS(HScrollBar);
	PMREGISTER_CLASS(VScrollBar);
	PMREGISTER_CLASS(ProgressBar);
	PMREGISTER_ABSTRACT_CLASS(Slider);
	PMREGISTER_CLASS(HSlider);
	PMREGISTER_CLASS(VSlider);
	PMREGISTER_CLASS(Popup);
	PMREGISTER_CLASS(PopupPanel);
	PMREGISTER_CLASS(MenuBar);
	PMREGISTER_CLASS(MenuButton);
	PMREGISTER_CLASS(CheckBox);
	PMREGISTER_CLASS(CheckButton);
	PMREGISTER_CLASS(LinkButton);
	PMREGISTER_CLASS(Panel);
	PMREGISTER_VIRTUAL_CLASS(Range);

	OS::get_singleton()->yield(); // may take time to init

	PMREGISTER_CLASS(TextureRect);
	PMREGISTER_CLASS(ColorRect);
	PMREGISTER_CLASS(NinePatchRect);
	PMREGISTER_CLASS(ReferenceRect);
	PMREGISTER_CLASS(AspectRatioContainer);
	PMREGISTER_CLASS(TabContainer);
	PMREGISTER_CLASS(TabBar);
	PMREGISTER_ABSTRACT_CLASS(Separator);
	PMREGISTER_CLASS(HSeparator);
	PMREGISTER_CLASS(VSeparator);
	PMREGISTER_CLASS(TextureButton);
	PMREGISTER_CLASS(Container);
	PMREGISTER_CLASS(BoxContainer);
	PMREGISTER_CLASS(HBoxContainer);
	PMREGISTER_CLASS(VBoxContainer);
	PMREGISTER_CLASS(GridContainer);
	PMREGISTER_CLASS(CenterContainer);
	PMREGISTER_CLASS(ScrollContainer);
	PMREGISTER_CLASS(PanelContainer);
	PMREGISTER_CLASS(FlowContainer);
	PMREGISTER_CLASS(HFlowContainer);
	PMREGISTER_CLASS(VFlowContainer);
	PMREGISTER_CLASS(MarginContainer);

	OS::get_singleton()->yield(); // may take time to init

	PMREGISTER_CLASS(TextureProgressBar);
	PMREGISTER_CLASS(ItemList);

	PMREGISTER_CLASS(LineEdit);
	PMREGISTER_CLASS(VideoStreamPlayer);
	PMREGISTER_VIRTUAL_CLASS(VideoStreamPlayback);
	PMREGISTER_VIRTUAL_CLASS(VideoStream);

#ifndef ADVANCED_GUI_DISABLED
	PMREGISTER_CLASS(FileDialog);

	PMREGISTER_CLASS(PopupMenu);
	PMREGISTER_CLASS(Tree);

	PMREGISTER_CLASS(TextEdit);
	PMREGISTER_CLASS(CodeEdit);
	PMREGISTER_CLASS(SyntaxHighlighter);
	PMREGISTER_CLASS(CodeHighlighter);

	PMREGISTER_ABSTRACT_CLASS(TreeItem);
	PMREGISTER_CLASS(OptionButton);
	PMREGISTER_CLASS(SpinBox);
	PMREGISTER_CLASS(ColorPicker);
	PMREGISTER_CLASS(ColorPickerButton);
	PMREGISTER_CLASS(RichTextLabel);
	PMREGISTER_CLASS(RichTextEffect);
	PMREGISTER_CLASS(CharFXTransform);

	PMREGISTER_CLASS(AcceptDialog);
	PMREGISTER_CLASS(ConfirmationDialog);

	PMREGISTER_CLASS(SubViewportContainer);
	PMREGISTER_CLASS(SplitContainer);
	PMREGISTER_CLASS(HSplitContainer);
	PMREGISTER_CLASS(VSplitContainer);

	PMREGISTER_CLASS(GraphElement);
	PMREGISTER_CLASS(GraphNode);
	PMREGISTER_CLASS(GraphFrame);
	PMREGISTER_CLASS(GraphEdit);

	OS::get_singleton()->yield(); // may take time to init

	bool swap_cancel_ok = false;
	if (DisplayServer::get_singleton()) {
		swap_cancel_ok = GLOBAL_DEF_NOVAL("gui/common/swap_cancel_ok", bool(DisplayServer::get_singleton()->get_swap_cancel_ok()));
	}
	AcceptDialog::set_swap_cancel_ok(swap_cancel_ok);
#endif

	int root_dir = GLOBAL_GET("internationalization/rendering/root_node_layout_direction");
	Control::set_root_layout_direction(root_dir);
	Window::set_root_layout_direction(root_dir);

	/* REGISTER ANIMATION */
	PMREGISTER_CLASS(Tween);
	PMREGISTER_ABSTRACT_CLASS(Tweener);
	PMREGISTER_CLASS(PropertyTweener);
	PMREGISTER_CLASS(IntervalTweener);
	PMREGISTER_CLASS(CallbackTweener);
	PMREGISTER_CLASS(MethodTweener);

	PMREGISTER_ABSTRACT_CLASS(AnimationMixer);
	PMREGISTER_CLASS(AnimationPlayer);
	PMREGISTER_CLASS(AnimationTree);
	PMREGISTER_CLASS(AnimationNode);
	PMREGISTER_CLASS(AnimationRootNode);
	PMREGISTER_CLASS(AnimationNodeBlendTree);
	PMREGISTER_CLASS(AnimationNodeBlendSpace1D);
	PMREGISTER_CLASS(AnimationNodeBlendSpace2D);
	PMREGISTER_CLASS(AnimationNodeStateMachine);
	PMREGISTER_CLASS(AnimationNodeStateMachinePlayback);

	PMREGISTER_CLASS(AnimationNodeSync);
	PMREGISTER_CLASS(AnimationNodeStateMachineTransition);
	PMREGISTER_CLASS(AnimationNodeOutput);
	PMREGISTER_CLASS(AnimationNodeOneShot);
	PMREGISTER_CLASS(AnimationNodeAnimation);
	PMREGISTER_CLASS(AnimationNodeAdd2);
	PMREGISTER_CLASS(AnimationNodeAdd3);
	PMREGISTER_CLASS(AnimationNodeBlend2);
	PMREGISTER_CLASS(AnimationNodeBlend3);
	PMREGISTER_CLASS(AnimationNodeSub2);
	PMREGISTER_CLASS(AnimationNodeTimeScale);
	PMREGISTER_CLASS(AnimationNodeTimeSeek);
	PMREGISTER_CLASS(AnimationNodeTransition);

	PMREGISTER_CLASS(ShaderGlobalsOverride); // can be used in any shader

	OS::get_singleton()->yield(); // may take time to init

	/* REGISTER 3D */

#ifndef _3D_DISABLED
	PMREGISTER_CLASS(Node3D);
	PMREGISTER_ABSTRACT_CLASS(Node3DGizmo);
	PMREGISTER_CLASS(Skin);
	PMREGISTER_ABSTRACT_CLASS(SkinReference);
	PMREGISTER_CLASS(Skeleton3D);
	PMREGISTER_CLASS(ImporterMesh);
	PMREGISTER_CLASS(ImporterMeshInstance3D);
	PMREGISTER_VIRTUAL_CLASS(VisualInstance3D);
	PMREGISTER_VIRTUAL_CLASS(GeometryInstance3D);
	PMREGISTER_CLASS(Camera3D);
	PMREGISTER_CLASS(AudioListener3D);
	PMREGISTER_CLASS(XRCamera3D);
	PMREGISTER_CLASS(XRNode3D);
	PMREGISTER_CLASS(XRController3D);
	PMREGISTER_CLASS(XRAnchor3D);
	PMREGISTER_CLASS(XROrigin3D);
	PMREGISTER_CLASS(XRBodyModifier3D);
	PMREGISTER_CLASS(XRHandModifier3D);
	PMREGISTER_CLASS(XRFaceModifier3D);
	PMREGISTER_CLASS(MeshInstance3D);
	PMREGISTER_CLASS(OccluderInstance3D);
	PMREGISTER_ABSTRACT_CLASS(Occluder3D);
	PMREGISTER_CLASS(ArrayOccluder3D);
	PMREGISTER_CLASS(QuadOccluder3D);
	PMREGISTER_CLASS(BoxOccluder3D);
	PMREGISTER_CLASS(SphereOccluder3D);
	PMREGISTER_CLASS(PolygonOccluder3D);
	PMREGISTER_ABSTRACT_CLASS(SpriteBase3D);
	PMREGISTER_CLASS(Sprite3D);
	PMREGISTER_CLASS(AnimatedSprite3D);
	PMREGISTER_CLASS(Label3D);
	PMREGISTER_ABSTRACT_CLASS(Light3D);
	PMREGISTER_CLASS(DirectionalLight3D);
	PMREGISTER_CLASS(OmniLight3D);
	PMREGISTER_CLASS(SpotLight3D);
	PMREGISTER_CLASS(ReflectionProbe);
	PMREGISTER_CLASS(Decal);
	PMREGISTER_CLASS(VoxelGI);
	PMREGISTER_CLASS(VoxelGIData);
	PMREGISTER_CLASS(LightmapGI);
	PMREGISTER_CLASS(LightmapGIData);
	PMREGISTER_CLASS(LightmapProbe);
	PMREGISTER_ABSTRACT_CLASS(Lightmapper);
	PMREGISTER_CLASS(GPUParticles3D);
	PMREGISTER_ABSTRACT_CLASS(GPUParticlesCollision3D);
	PMREGISTER_CLASS(GPUParticlesCollisionBox3D);
	PMREGISTER_CLASS(GPUParticlesCollisionSphere3D);
	PMREGISTER_CLASS(GPUParticlesCollisionSDF3D);
	PMREGISTER_CLASS(GPUParticlesCollisionHeightField3D);
	PMREGISTER_ABSTRACT_CLASS(GPUParticlesAttractor3D);
	PMREGISTER_CLASS(GPUParticlesAttractorBox3D);
	PMREGISTER_CLASS(GPUParticlesAttractorSphere3D);
	PMREGISTER_CLASS(GPUParticlesAttractorVectorField3D);
	PMREGISTER_CLASS(CPUParticles3D);
	PMREGISTER_CLASS(Marker3D);
	PMREGISTER_CLASS(RootMotionView);
	PMREGISTER_VIRTUAL_CLASS(SkeletonModifier3D);

	OS::get_singleton()->yield(); // may take time to init

	PMREGISTER_ABSTRACT_CLASS(CollisionObject3D);
	PMREGISTER_ABSTRACT_CLASS(PhysicsBody3D);
	PMREGISTER_CLASS(StaticBody3D);
	PMREGISTER_CLASS(AnimatableBody3D);
	PMREGISTER_CLASS(RigidBody3D);
	PMREGISTER_CLASS(KinematicCollision3D);
	PMREGISTER_CLASS(CharacterBody3D);
	PMREGISTER_CLASS(SpringArm3D);

	PMREGISTER_CLASS(PhysicalBoneSimulator3D);
	PMREGISTER_CLASS(PhysicalBone3D);
	PMREGISTER_CLASS(SoftBody3D);

	PMREGISTER_CLASS(SkeletonIK3D);
	PMREGISTER_CLASS(BoneAttachment3D);

	PMREGISTER_CLASS(VehicleBody3D);
	PMREGISTER_CLASS(VehicleWheel3D);
	PMREGISTER_CLASS(Area3D);
	PMREGISTER_CLASS(CollisionShape3D);
	PMREGISTER_CLASS(CollisionPolygon3D);
	PMREGISTER_CLASS(RayCast3D);
	PMREGISTER_CLASS(ShapeCast3D);
	PMREGISTER_CLASS(MultiMeshInstance3D);

	PMREGISTER_CLASS(Curve3D);
	PMREGISTER_CLASS(Path3D);
	PMREGISTER_CLASS(PathFollow3D);
	PMREGISTER_CLASS(VisibleOnScreenNotifier3D);
	PMREGISTER_CLASS(VisibleOnScreenEnabler3D);
	PMREGISTER_CLASS(WorldEnvironment);
	PMREGISTER_CLASS(FogVolume);
	PMREGISTER_CLASS(FogMaterial);
	PMREGISTER_CLASS(RemoteTransform3D);

	PMREGISTER_ABSTRACT_CLASS(Joint3D);
	PMREGISTER_CLASS(PinJoint3D);
	PMREGISTER_CLASS(HingeJoint3D);
	PMREGISTER_CLASS(SliderJoint3D);
	PMREGISTER_CLASS(ConeTwistJoint3D);
	PMREGISTER_CLASS(Generic6DOFJoint3D);

	PMREGISTER_CLASS(NavigationRegion3D);
	PMREGISTER_CLASS(NavigationAgent3D);
	PMREGISTER_CLASS(NavigationObstacle3D);
	PMREGISTER_CLASS(NavigationLink3D);

	OS::get_singleton()->yield(); // may take time to init
#endif // _3D_DISABLED

	/* REGISTER SHADER */

	PMREGISTER_CLASS(Shader);
	PMREGISTER_CLASS(VisualShader);
	PMREGISTER_CLASS(ShaderInclude);
	PMREGISTER_ABSTRACT_CLASS(VisualShaderNode);
	PMREGISTER_CLASS(VisualShaderNodeCustom);
	PMREGISTER_CLASS(VisualShaderNodeInput);
	PMREGISTER_ABSTRACT_CLASS(VisualShaderNodeOutput);
	PMREGISTER_ABSTRACT_CLASS(VisualShaderNodeResizableBase);
	PMREGISTER_ABSTRACT_CLASS(VisualShaderNodeGroupBase);
	PMREGISTER_ABSTRACT_CLASS(VisualShaderNodeConstant);
	PMREGISTER_ABSTRACT_CLASS(VisualShaderNodeVectorBase);
	PMREGISTER_CLASS(VisualShaderNodeFrame);
#ifndef DISABLE_DEPRECATED
	PMREGISTER_CLASS(VisualShaderNodeComment); // Deprecated, just for compatibility.
#endif
	PMREGISTER_CLASS(VisualShaderNodeFloatConstant);
	PMREGISTER_CLASS(VisualShaderNodeIntConstant);
	PMREGISTER_CLASS(VisualShaderNodeUIntConstant);
	PMREGISTER_CLASS(VisualShaderNodeBooleanConstant);
	PMREGISTER_CLASS(VisualShaderNodeColorConstant);
	PMREGISTER_CLASS(VisualShaderNodeVec2Constant);
	PMREGISTER_CLASS(VisualShaderNodeVec3Constant);
	PMREGISTER_CLASS(VisualShaderNodeVec4Constant);
	PMREGISTER_CLASS(VisualShaderNodeTransformConstant);
	PMREGISTER_CLASS(VisualShaderNodeFloatOp);
	PMREGISTER_CLASS(VisualShaderNodeIntOp);
	PMREGISTER_CLASS(VisualShaderNodeUIntOp);
	PMREGISTER_CLASS(VisualShaderNodeVectorOp);
	PMREGISTER_CLASS(VisualShaderNodeColorOp);
	PMREGISTER_CLASS(VisualShaderNodeTransformOp);
	PMREGISTER_CLASS(VisualShaderNodeTransformVecMult);
	PMREGISTER_CLASS(VisualShaderNodeFloatFunc);
	PMREGISTER_CLASS(VisualShaderNodeIntFunc);
	PMREGISTER_CLASS(VisualShaderNodeUIntFunc);
	PMREGISTER_CLASS(VisualShaderNodeVectorFunc);
	PMREGISTER_CLASS(VisualShaderNodeColorFunc);
	PMREGISTER_CLASS(VisualShaderNodeTransformFunc);
	PMREGISTER_CLASS(VisualShaderNodeUVFunc);
	PMREGISTER_CLASS(VisualShaderNodeUVPolarCoord);
	PMREGISTER_CLASS(VisualShaderNodeDotProduct);
	PMREGISTER_CLASS(VisualShaderNodeVectorLen);
	PMREGISTER_CLASS(VisualShaderNodeDeterminant);
	PMREGISTER_CLASS(VisualShaderNodeDerivativeFunc);
	PMREGISTER_CLASS(VisualShaderNodeClamp);
	PMREGISTER_CLASS(VisualShaderNodeFaceForward);
	PMREGISTER_CLASS(VisualShaderNodeOuterProduct);
	PMREGISTER_CLASS(VisualShaderNodeSmoothStep);
	PMREGISTER_CLASS(VisualShaderNodeStep);
	PMREGISTER_CLASS(VisualShaderNodeVectorDistance);
	PMREGISTER_CLASS(VisualShaderNodeVectorRefract);
	PMREGISTER_CLASS(VisualShaderNodeMix);
	PMREGISTER_CLASS(VisualShaderNodeVectorCompose);
	PMREGISTER_CLASS(VisualShaderNodeTransformCompose);
	PMREGISTER_CLASS(VisualShaderNodeVectorDecompose);
	PMREGISTER_CLASS(VisualShaderNodeTransformDecompose);
	PMREGISTER_CLASS(VisualShaderNodeTexture);
	PMREGISTER_CLASS(VisualShaderNodeCurveTexture);
	PMREGISTER_CLASS(VisualShaderNodeCurveXYZTexture);
	PMREGISTER_ABSTRACT_CLASS(VisualShaderNodeSample3D);
	PMREGISTER_CLASS(VisualShaderNodeTexture2DArray);
	PMREGISTER_CLASS(VisualShaderNodeTexture3D);
	PMREGISTER_CLASS(VisualShaderNodeCubemap);
	PMREGISTER_ABSTRACT_CLASS(VisualShaderNodeParameter);
	PMREGISTER_CLASS(VisualShaderNodeParameterRef);
	PMREGISTER_CLASS(VisualShaderNodeFloatParameter);
	PMREGISTER_CLASS(VisualShaderNodeIntParameter);
	PMREGISTER_CLASS(VisualShaderNodeUIntParameter);
	PMREGISTER_CLASS(VisualShaderNodeBooleanParameter);
	PMREGISTER_CLASS(VisualShaderNodeColorParameter);
	PMREGISTER_CLASS(VisualShaderNodeVec2Parameter);
	PMREGISTER_CLASS(VisualShaderNodeVec3Parameter);
	PMREGISTER_CLASS(VisualShaderNodeVec4Parameter);
	PMREGISTER_CLASS(VisualShaderNodeTransformParameter);
	PMREGISTER_ABSTRACT_CLASS(VisualShaderNodeTextureParameter);
	PMREGISTER_CLASS(VisualShaderNodeTexture2DParameter);
	PMREGISTER_CLASS(VisualShaderNodeTextureParameterTriplanar);
	PMREGISTER_CLASS(VisualShaderNodeTexture2DArrayParameter);
	PMREGISTER_CLASS(VisualShaderNodeTexture3DParameter);
	PMREGISTER_CLASS(VisualShaderNodeCubemapParameter);
	PMREGISTER_CLASS(VisualShaderNodeLinearSceneDepth);
	PMREGISTER_CLASS(VisualShaderNodeWorldPositionFromDepth);
	PMREGISTER_CLASS(VisualShaderNodeScreenNormalWorldSpace);
	PMREGISTER_CLASS(VisualShaderNodeIf);
	PMREGISTER_CLASS(VisualShaderNodeSwitch);
	PMREGISTER_CLASS(VisualShaderNodeFresnel);
	PMREGISTER_CLASS(VisualShaderNodeExpression);
	PMREGISTER_CLASS(VisualShaderNodeGlobalExpression);
	PMREGISTER_CLASS(VisualShaderNodeIs);
	PMREGISTER_CLASS(VisualShaderNodeCompare);
	PMREGISTER_CLASS(VisualShaderNodeMultiplyAdd);
	PMREGISTER_CLASS(VisualShaderNodeBillboard);
	PMREGISTER_CLASS(VisualShaderNodeDistanceFade);
	PMREGISTER_CLASS(VisualShaderNodeProximityFade);
	PMREGISTER_CLASS(VisualShaderNodeRandomRange);
	PMREGISTER_CLASS(VisualShaderNodeRemap);
	PMREGISTER_CLASS(VisualShaderNodeRotationByAxis);
	PMREGISTER_ABSTRACT_CLASS(VisualShaderNodeVarying);
	PMREGISTER_CLASS(VisualShaderNodeVaryingSetter);
	PMREGISTER_CLASS(VisualShaderNodeVaryingGetter);
	PMREGISTER_CLASS(VisualShaderNodeReroute);

	PMREGISTER_CLASS(VisualShaderNodeSDFToScreenUV);
	PMREGISTER_CLASS(VisualShaderNodeScreenUVToSDF);
	PMREGISTER_CLASS(VisualShaderNodeTextureSDF);
	PMREGISTER_CLASS(VisualShaderNodeTextureSDFNormal);
	PMREGISTER_CLASS(VisualShaderNodeSDFRaymarch);

	PMREGISTER_CLASS(VisualShaderNodeParticleOutput);
	PMREGISTER_ABSTRACT_CLASS(VisualShaderNodeParticleEmitter);
	PMREGISTER_CLASS(VisualShaderNodeParticleSphereEmitter);
	PMREGISTER_CLASS(VisualShaderNodeParticleBoxEmitter);
	PMREGISTER_CLASS(VisualShaderNodeParticleRingEmitter);
	PMREGISTER_CLASS(VisualShaderNodeParticleMeshEmitter);
	PMREGISTER_CLASS(VisualShaderNodeParticleMultiplyByAxisAngle);
	PMREGISTER_CLASS(VisualShaderNodeParticleConeVelocity);
	PMREGISTER_CLASS(VisualShaderNodeParticleRandomness);
	PMREGISTER_CLASS(VisualShaderNodeParticleAccelerator);
	PMREGISTER_CLASS(VisualShaderNodeParticleEmit);

	PMREGISTER_VIRTUAL_CLASS(Material);
	PMREGISTER_CLASS(PlaceholderMaterial);
	PMREGISTER_CLASS(ShaderMaterial);
	PMREGISTER_ABSTRACT_CLASS(CanvasItem);
	PMREGISTER_CLASS(CanvasTexture);
	PMREGISTER_CLASS(CanvasItemMaterial);
	SceneTree::add_idle_callback(CanvasItemMaterial::flush_changes);
	CanvasItemMaterial::init_shaders();

	/* REGISTER 2D */

	PMREGISTER_CLASS(Node2D);
	PMREGISTER_CLASS(CanvasGroup);
	PMREGISTER_CLASS(CPUParticles2D);
	PMREGISTER_CLASS(GPUParticles2D);
	PMREGISTER_CLASS(Sprite2D);
	PMREGISTER_CLASS(SpriteFrames);
	PMREGISTER_CLASS(AnimatedSprite2D);
	PMREGISTER_CLASS(Marker2D);
	PMREGISTER_CLASS(Line2D);
	PMREGISTER_CLASS(MeshInstance2D);
	PMREGISTER_CLASS(MultiMeshInstance2D);
	PMREGISTER_ABSTRACT_CLASS(CollisionObject2D);
	PMREGISTER_ABSTRACT_CLASS(PhysicsBody2D);
	PMREGISTER_CLASS(StaticBody2D);
	PMREGISTER_CLASS(AnimatableBody2D);
	PMREGISTER_CLASS(RigidBody2D);
	PMREGISTER_CLASS(CharacterBody2D);
	PMREGISTER_CLASS(KinematicCollision2D);
	PMREGISTER_CLASS(Area2D);
	PMREGISTER_CLASS(CollisionShape2D);
	PMREGISTER_CLASS(CollisionPolygon2D);
	PMREGISTER_CLASS(RayCast2D);
	PMREGISTER_CLASS(ShapeCast2D);
	PMREGISTER_CLASS(VisibleOnScreenNotifier2D);
	PMREGISTER_CLASS(VisibleOnScreenEnabler2D);
	PMREGISTER_CLASS(Polygon2D);
	PMREGISTER_CLASS(Skeleton2D);
	PMREGISTER_CLASS(Bone2D);
	PMREGISTER_ABSTRACT_CLASS(Light2D);
	PMREGISTER_CLASS(PointLight2D);
	PMREGISTER_CLASS(DirectionalLight2D);
	PMREGISTER_CLASS(LightOccluder2D);
	PMREGISTER_CLASS(OccluderPolygon2D);
	PMREGISTER_CLASS(BackBufferCopy);

	OS::get_singleton()->yield(); // may take time to init

	PMREGISTER_CLASS(Camera2D);
	PMREGISTER_CLASS(AudioListener2D);
	PMREGISTER_ABSTRACT_CLASS(Joint2D);
	PMREGISTER_CLASS(PinJoint2D);
	PMREGISTER_CLASS(GrooveJoint2D);
	PMREGISTER_CLASS(DampedSpringJoint2D);
	PMREGISTER_CLASS(TileSet);
	PMREGISTER_ABSTRACT_CLASS(TileSetSource);
	PMREGISTER_CLASS(TileSetAtlasSource);
	PMREGISTER_CLASS(TileSetScenesCollectionSource);
	PMREGISTER_CLASS(TileMapPattern);
	PMREGISTER_CLASS(TileData);
	PMREGISTER_CLASS(TileMap);
	PMREGISTER_CLASS(TileMapLayer);
	PMREGISTER_CLASS(Parallax2D);
	PMREGISTER_CLASS(ParallaxBackground);
	PMREGISTER_CLASS(ParallaxLayer);
	PMREGISTER_CLASS(TouchScreenButton);
	PMREGISTER_CLASS(RemoteTransform2D);

	PMREGISTER_CLASS(SkeletonModificationStack2D);
	PMREGISTER_CLASS(SkeletonModification2D);
	PMREGISTER_CLASS(SkeletonModification2DLookAt);
	PMREGISTER_CLASS(SkeletonModification2DCCDIK);
	PMREGISTER_CLASS(SkeletonModification2DFABRIK);
	PMREGISTER_CLASS(SkeletonModification2DJiggle);
	PMREGISTER_CLASS(SkeletonModification2DTwoBoneIK);
	PMREGISTER_CLASS(SkeletonModification2DStackHolder);

	PMREGISTER_CLASS(PhysicalBone2D);
	PMREGISTER_CLASS(SkeletonModification2DPhysicalBones);

	OS::get_singleton()->yield(); // may take time to init

	/* REGISTER RESOURCES */

	PMREGISTER_ABSTRACT_CLASS(Shader);
	PMREGISTER_CLASS(ParticleProcessMaterial);
	SceneTree::add_idle_callback(ParticleProcessMaterial::flush_changes);
	ParticleProcessMaterial::init_shaders();

	PMREGISTER_VIRTUAL_CLASS(Mesh);
	PMREGISTER_CLASS(MeshConvexDecompositionSettings);
	PMREGISTER_CLASS(ArrayMesh);
	PMREGISTER_CLASS(PlaceholderMesh);
	PMREGISTER_CLASS(ImmediateMesh);
	PMREGISTER_CLASS(MultiMesh);
	PMREGISTER_CLASS(SurfaceTool);
	PMREGISTER_CLASS(MeshDataTool);

#ifndef _3D_DISABLED
	PMREGISTER_CLASS(AudioStreamPlayer3D);
	PMREGISTER_VIRTUAL_CLASS(PrimitiveMesh);
	PMREGISTER_CLASS(BoxMesh);
	PMREGISTER_CLASS(CapsuleMesh);
	PMREGISTER_CLASS(CylinderMesh);
	PMREGISTER_CLASS(PlaneMesh);
	PMREGISTER_CLASS(PrismMesh);
	PMREGISTER_CLASS(QuadMesh);
	PMREGISTER_CLASS(SphereMesh);
	PMREGISTER_CLASS(TextMesh);
	PMREGISTER_CLASS(TorusMesh);
	PMREGISTER_CLASS(TubeTrailMesh);
	PMREGISTER_CLASS(RibbonTrailMesh);
	PMREGISTER_CLASS(PointMesh);
	PMREGISTER_ABSTRACT_CLASS(BaseMaterial3D);
	PMREGISTER_CLASS(StandardMaterial3D);
	PMREGISTER_CLASS(ORMMaterial3D);
	PMREGISTER_CLASS(ProceduralSkyMaterial);
	PMREGISTER_CLASS(PanoramaSkyMaterial);
	PMREGISTER_CLASS(PhysicalSkyMaterial);
	SceneTree::add_idle_callback(BaseMaterial3D::flush_changes);
	BaseMaterial3D::init_shaders();

	PMREGISTER_CLASS(MeshLibrary);
	PMREGISTER_CLASS(NavigationMeshSourceGeometryData3D);

	OS::get_singleton()->yield(); // may take time to init

	PMREGISTER_ABSTRACT_CLASS(Shape3D);
	PMREGISTER_CLASS(SeparationRayShape3D);
	PMREGISTER_CLASS(SphereShape3D);
	PMREGISTER_CLASS(BoxShape3D);
	PMREGISTER_CLASS(CapsuleShape3D);
	PMREGISTER_CLASS(CylinderShape3D);
	PMREGISTER_CLASS(HeightMapShape3D);
	PMREGISTER_CLASS(WorldBoundaryShape3D);
	PMREGISTER_CLASS(ConvexPolygonShape3D);
	PMREGISTER_CLASS(ConcavePolygonShape3D);
	PMREGISTER_CLASS(World3D);

	OS::get_singleton()->yield(); // may take time to init
#endif // _3D_DISABLED

	PMREGISTER_CLASS(PhysicsMaterial);
	PMREGISTER_CLASS(Compositor);
	PMREGISTER_CLASS(Environment);
	PMREGISTER_VIRTUAL_CLASS(CameraAttributes);
	PMREGISTER_CLASS(CameraAttributesPhysical);
	PMREGISTER_CLASS(CameraAttributesPractical);
	PMREGISTER_CLASS(World2D);
	PMREGISTER_VIRTUAL_CLASS(Texture);
	PMREGISTER_VIRTUAL_CLASS(Texture2D);
	PMREGISTER_CLASS(Sky);
	PMREGISTER_CLASS(CompressedTexture2D);
	PMREGISTER_CLASS(PortableCompressedTexture2D);
	PMREGISTER_CLASS(ImageTexture);
	PMREGISTER_CLASS(AtlasTexture);
	PMREGISTER_CLASS(MeshTexture);
	PMREGISTER_CLASS(CurveTexture);
	PMREGISTER_CLASS(CurveXYZTexture);
	PMREGISTER_CLASS(GradientTexture1D);
	PMREGISTER_CLASS(GradientTexture2D);
	PMREGISTER_CLASS(AnimatedTexture);
	PMREGISTER_CLASS(CameraTexture);
	PMREGISTER_VIRTUAL_CLASS(TextureLayered);
	PMREGISTER_ABSTRACT_CLASS(ImageTextureLayered);
	PMREGISTER_VIRTUAL_CLASS(Texture3D);
	PMREGISTER_CLASS(ImageTexture3D);
	PMREGISTER_CLASS(CompressedTexture3D);
	PMREGISTER_CLASS(Cubemap);
	PMREGISTER_CLASS(CubemapArray);
	PMREGISTER_CLASS(Texture2DArray);
	PMREGISTER_ABSTRACT_CLASS(CompressedTextureLayered);
	PMREGISTER_CLASS(CompressedCubemap);
	PMREGISTER_CLASS(CompressedCubemapArray);
	PMREGISTER_CLASS(CompressedTexture2DArray);
	PMREGISTER_CLASS(PlaceholderTexture2D);
	PMREGISTER_CLASS(PlaceholderTexture3D);
	PMREGISTER_ABSTRACT_CLASS(PlaceholderTextureLayered);
	PMREGISTER_CLASS(PlaceholderTexture2DArray);
	PMREGISTER_CLASS(PlaceholderCubemap);
	PMREGISTER_CLASS(PlaceholderCubemapArray);

	// These classes are part of renderer_rd
	PMREGISTER_CLASS(Texture2DRD);
	PMREGISTER_ABSTRACT_CLASS(TextureLayeredRD);
	PMREGISTER_CLASS(Texture2DArrayRD);
	PMREGISTER_CLASS(TextureCubemapRD);
	PMREGISTER_CLASS(TextureCubemapArrayRD);
	PMREGISTER_CLASS(Texture3DRD);

	PMREGISTER_CLASS(Animation);
	PMREGISTER_CLASS(AnimationLibrary);

	PMREGISTER_ABSTRACT_CLASS(Font);
	PMREGISTER_CLASS(FontFile);
	PMREGISTER_CLASS(FontVariation);
	PMREGISTER_CLASS(SystemFont);

	PMREGISTER_CLASS(Curve);

	PMREGISTER_CLASS(LabelSettings);

	PMREGISTER_CLASS(TextLine);
	PMREGISTER_CLASS(TextParagraph);

	PMREGISTER_VIRTUAL_CLASS(StyleBox);
	PMREGISTER_CLASS(StyleBoxEmpty);
	PMREGISTER_CLASS(StyleBoxTexture);
	PMREGISTER_CLASS(StyleBoxFlat);
	PMREGISTER_CLASS(StyleBoxLine);
	PMREGISTER_CLASS(Theme);

	PMREGISTER_CLASS(BitMap);
	PMREGISTER_CLASS(Gradient);

	PMREGISTER_CLASS(SkeletonProfile);
	PMREGISTER_CLASS(SkeletonProfileHumanoid);
	PMREGISTER_CLASS(BoneMap);

	OS::get_singleton()->yield(); // may take time to init

	PMREGISTER_CLASS(AudioStreamPlayer);
	PMREGISTER_CLASS(AudioStreamWAV);
	PMREGISTER_CLASS(AudioStreamPolyphonic);
	PMREGISTER_ABSTRACT_CLASS(AudioStreamPlaybackPolyphonic);

	OS::get_singleton()->yield(); // may take time to init

	PMREGISTER_CLASS(AudioStreamPlayer2D);
	PMREGISTER_ABSTRACT_CLASS(Shape2D);
	PMREGISTER_CLASS(WorldBoundaryShape2D);
	PMREGISTER_CLASS(SegmentShape2D);
	PMREGISTER_CLASS(SeparationRayShape2D);
	PMREGISTER_CLASS(CircleShape2D);
	PMREGISTER_CLASS(RectangleShape2D);
	PMREGISTER_CLASS(CapsuleShape2D);
	PMREGISTER_CLASS(ConvexPolygonShape2D);
	PMREGISTER_CLASS(ConcavePolygonShape2D);
	PMREGISTER_CLASS(Curve2D);
	PMREGISTER_CLASS(Path2D);
	PMREGISTER_CLASS(PathFollow2D);
	PMREGISTER_CLASS(PolygonPathFinder);

	PMREGISTER_CLASS(NavigationMesh);
	PMREGISTER_CLASS(NavigationMeshSourceGeometryData2D);
	PMREGISTER_CLASS(NavigationPolygon);
	PMREGISTER_CLASS(NavigationRegion2D);
	PMREGISTER_CLASS(NavigationAgent2D);
	PMREGISTER_CLASS(NavigationObstacle2D);
	PMREGISTER_CLASS(NavigationLink2D);

	OS::get_singleton()->yield(); // may take time to init

	PMREGISTER_ABSTRACT_CLASS(SceneState);
	PMREGISTER_CLASS(PackedScene);

	PMREGISTER_CLASS(SceneTree);
	PMREGISTER_ABSTRACT_CLASS(SceneTreeTimer); // sorry, you can't create it

#ifndef DISABLE_DEPRECATED
	// Dropped in 4.0, near approximation.
	ClassDB::add_compatibility_class("AnimationTreePlayer", "AnimationTree");
	ClassDB::add_compatibility_class("BakedLightmap", "LightmapGI");
	ClassDB::add_compatibility_class("BakedLightmapData", "LightmapGIData");
	ClassDB::add_compatibility_class("BitmapFont", "FontFile");
	ClassDB::add_compatibility_class("DynamicFont", "FontFile");
	ClassDB::add_compatibility_class("DynamicFontData", "FontFile");
	ClassDB::add_compatibility_class("Navigation3D", "Node3D");
	ClassDB::add_compatibility_class("Navigation2D", "Node2D");
	ClassDB::add_compatibility_class("OpenSimplexNoise", "FastNoiseLite");
	ClassDB::add_compatibility_class("ProximityGroup", "Node3D");
	ClassDB::add_compatibility_class("ToolButton", "Button");
	ClassDB::add_compatibility_class("YSort", "Node2D");
	// Portal and room occlusion was replaced by raster occlusion (OccluderInstance3D node).
	ClassDB::add_compatibility_class("Portal", "Node3D");
	ClassDB::add_compatibility_class("Room", "Node3D");
	ClassDB::add_compatibility_class("RoomManager", "Node3D");
	ClassDB::add_compatibility_class("RoomGroup", "Node3D");
	ClassDB::add_compatibility_class("Occluder", "Node3D");
	// The OccluderShapeSphere resource (used in the old Occluder node) is not present anymore.
	ClassDB::add_compatibility_class("OccluderShapeSphere", "Resource");

	// Renamed in 4.0.
	// Keep alphabetical ordering to easily locate classes and avoid duplicates.
	ClassDB::add_compatibility_class("AnimatedSprite", "AnimatedSprite2D");
	ClassDB::add_compatibility_class("Area", "Area3D");
	ClassDB::add_compatibility_class("ARVRCamera", "XRCamera3D");
	ClassDB::add_compatibility_class("ARVRController", "XRController3D");
	ClassDB::add_compatibility_class("ARVRAnchor", "XRAnchor3D");
	ClassDB::add_compatibility_class("ARVRInterface", "XRInterface");
	ClassDB::add_compatibility_class("ARVROrigin", "XROrigin3D");
	ClassDB::add_compatibility_class("ARVRPositionalTracker", "XRPositionalTracker");
	ClassDB::add_compatibility_class("ARVRServer", "XRServer");
	ClassDB::add_compatibility_class("AStar", "AStar3D");
	ClassDB::add_compatibility_class("BoneAttachment", "BoneAttachment3D");
	ClassDB::add_compatibility_class("BoxShape", "BoxShape3D");
	ClassDB::add_compatibility_class("Camera", "Camera3D");
	ClassDB::add_compatibility_class("CapsuleShape", "CapsuleShape3D");
	ClassDB::add_compatibility_class("ClippedCamera", "ClippedCamera3D");
	ClassDB::add_compatibility_class("CollisionObject", "CollisionObject3D");
	ClassDB::add_compatibility_class("CollisionPolygon", "CollisionPolygon3D");
	ClassDB::add_compatibility_class("CollisionShape", "CollisionShape3D");
	ClassDB::add_compatibility_class("ConcavePolygonShape", "ConcavePolygonShape3D");
	ClassDB::add_compatibility_class("ConeTwistJoint", "ConeTwistJoint3D");
	ClassDB::add_compatibility_class("ConvexPolygonShape", "ConvexPolygonShape3D");
	ClassDB::add_compatibility_class("CPUParticles", "CPUParticles3D");
	ClassDB::add_compatibility_class("CSGBox", "CSGBox3D");
	ClassDB::add_compatibility_class("CSGCombiner", "CSGCombiner3D");
	ClassDB::add_compatibility_class("CSGCylinder", "CSGCylinder3D");
	ClassDB::add_compatibility_class("CSGMesh", "CSGMesh3D");
	ClassDB::add_compatibility_class("CSGPolygon", "CSGPolygon3D");
	ClassDB::add_compatibility_class("CSGPrimitive", "CSGPrimitive3D");
	ClassDB::add_compatibility_class("CSGShape", "CSGShape3D");
	ClassDB::add_compatibility_class("CSGSphere", "CSGSphere3D");
	ClassDB::add_compatibility_class("CSGTorus", "CSGTorus3D");
	ClassDB::add_compatibility_class("CubeMesh", "BoxMesh");
	ClassDB::add_compatibility_class("CylinderShape", "CylinderShape3D");
	ClassDB::add_compatibility_class("DirectionalLight", "DirectionalLight3D");
	ClassDB::add_compatibility_class("EditorSpatialGizmo", "EditorNode3DGizmo");
	ClassDB::add_compatibility_class("EditorSpatialGizmoPlugin", "EditorNode3DGizmoPlugin");
	ClassDB::add_compatibility_class("Generic6DOFJoint", "Generic6DOFJoint3D");
	ClassDB::add_compatibility_class("GIProbe", "VoxelGI");
	ClassDB::add_compatibility_class("GIProbeData", "VoxelGIData");
	ClassDB::add_compatibility_class("GradientTexture", "GradientTexture1D");
	ClassDB::add_compatibility_class("HeightMapShape", "HeightMapShape3D");
	ClassDB::add_compatibility_class("HingeJoint", "HingeJoint3D");
	ClassDB::add_compatibility_class("Joint", "Joint3D");
	ClassDB::add_compatibility_class("KinematicBody", "CharacterBody3D");
	ClassDB::add_compatibility_class("KinematicBody2D", "CharacterBody2D");
	ClassDB::add_compatibility_class("KinematicCollision", "KinematicCollision3D");
	ClassDB::add_compatibility_class("Light", "Light3D");
	ClassDB::add_compatibility_class("Light2D", "PointLight2D");
	ClassDB::add_compatibility_class("LineShape2D", "WorldBoundaryShape2D");
	ClassDB::add_compatibility_class("Listener", "AudioListener3D");
	ClassDB::add_compatibility_class("MeshInstance", "MeshInstance3D");
	ClassDB::add_compatibility_class("MultiMeshInstance", "MultiMeshInstance3D");
	ClassDB::add_compatibility_class("NavigationAgent", "NavigationAgent3D");
	ClassDB::add_compatibility_class("NavigationMeshInstance", "NavigationRegion3D");
	ClassDB::add_compatibility_class("NavigationObstacle", "NavigationObstacle3D");
	ClassDB::add_compatibility_class("NavigationPolygonInstance", "NavigationRegion2D");
	ClassDB::add_compatibility_class("NavigationRegion", "NavigationRegion3D");
	ClassDB::add_compatibility_class("Navigation2DServer", "NavigationServer2D");
	ClassDB::add_compatibility_class("NavigationServer", "NavigationServer3D");
	ClassDB::add_compatibility_class("OmniLight", "OmniLight3D");
	ClassDB::add_compatibility_class("PanoramaSky", "Sky");
	ClassDB::add_compatibility_class("Particles", "GPUParticles3D");
	ClassDB::add_compatibility_class("Particles2D", "GPUParticles2D");
	ClassDB::add_compatibility_class("ParticlesMaterial", "ParticleProcessMaterial");
	ClassDB::add_compatibility_class("Path", "Path3D");
	ClassDB::add_compatibility_class("PathFollow", "PathFollow3D");
	ClassDB::add_compatibility_class("PhysicalBone", "PhysicalBone3D");
	ClassDB::add_compatibility_class("Physics2DDirectBodyState", "PhysicsDirectBodyState2D");
	ClassDB::add_compatibility_class("Physics2DDirectSpaceState", "PhysicsDirectSpaceState2D");
	ClassDB::add_compatibility_class("Physics2DServer", "PhysicsServer2D");
	ClassDB::add_compatibility_class("Physics2DShapeQueryParameters", "PhysicsShapeQueryParameters2D");
	ClassDB::add_compatibility_class("Physics2DTestMotionResult", "PhysicsTestMotionResult2D");
	ClassDB::add_compatibility_class("PhysicsBody", "PhysicsBody3D");
	ClassDB::add_compatibility_class("PhysicsDirectBodyState", "PhysicsDirectBodyState3D");
	ClassDB::add_compatibility_class("PhysicsDirectSpaceState", "PhysicsDirectSpaceState3D");
	ClassDB::add_compatibility_class("PhysicsServer", "PhysicsServer3D");
	ClassDB::add_compatibility_class("PhysicsShapeQueryParameters", "PhysicsShapeQueryParameters3D");
	ClassDB::add_compatibility_class("PinJoint", "PinJoint3D");
	ClassDB::add_compatibility_class("PlaneShape", "WorldBoundaryShape3D");
	ClassDB::add_compatibility_class("Position2D", "Marker2D");
	ClassDB::add_compatibility_class("Position3D", "Marker3D");
	ClassDB::add_compatibility_class("ProceduralSky", "Sky");
	ClassDB::add_compatibility_class("RayCast", "RayCast3D");
	ClassDB::add_compatibility_class("RayShape", "SeparationRayShape3D");
	ClassDB::add_compatibility_class("RayShape2D", "SeparationRayShape2D");
	ClassDB::add_compatibility_class("RemoteTransform", "RemoteTransform3D");
	ClassDB::add_compatibility_class("RigidBody", "RigidBody3D");
	ClassDB::add_compatibility_class("RigidDynamicBody2D", "RigidBody2D");
	ClassDB::add_compatibility_class("RigidDynamicBody3D", "RigidBody3D");
	ClassDB::add_compatibility_class("Shape", "Shape3D");
	ClassDB::add_compatibility_class("ShortCut", "Shortcut");
	ClassDB::add_compatibility_class("Skeleton", "Skeleton3D");
	ClassDB::add_compatibility_class("SkeletonIK", "SkeletonIK3D");
	ClassDB::add_compatibility_class("SliderJoint", "SliderJoint3D");
	ClassDB::add_compatibility_class("SoftBody", "SoftBody3D");
	ClassDB::add_compatibility_class("SoftDynamicBody3D", "SoftBody3D");
	ClassDB::add_compatibility_class("Spatial", "Node3D");
	ClassDB::add_compatibility_class("SpatialGizmo", "Node3DGizmo");
	ClassDB::add_compatibility_class("SpatialMaterial", "StandardMaterial3D");
	ClassDB::add_compatibility_class("SphereShape", "SphereShape3D");
	ClassDB::add_compatibility_class("SpotLight", "SpotLight3D");
	ClassDB::add_compatibility_class("SpringArm", "SpringArm3D");
	ClassDB::add_compatibility_class("Sprite", "Sprite2D");
	ClassDB::add_compatibility_class("StaticBody", "StaticBody3D");
	ClassDB::add_compatibility_class("StreamTexture", "CompressedTexture2D");
	ClassDB::add_compatibility_class("TextureProgress", "TextureProgressBar");
	ClassDB::add_compatibility_class("VehicleBody", "VehicleBody3D");
	ClassDB::add_compatibility_class("VehicleWheel", "VehicleWheel3D");
	ClassDB::add_compatibility_class("VideoPlayer", "VideoStreamPlayer");
	ClassDB::add_compatibility_class("ViewportContainer", "SubViewportContainer");
	ClassDB::add_compatibility_class("Viewport", "SubViewport");
	ClassDB::add_compatibility_class("VisibilityEnabler", "VisibleOnScreenEnabler3D");
	ClassDB::add_compatibility_class("VisibilityNotifier", "VisibleOnScreenNotifier3D");
	ClassDB::add_compatibility_class("VisibilityNotifier2D", "VisibleOnScreenNotifier2D");
	ClassDB::add_compatibility_class("VisibilityNotifier3D", "VisibleOnScreenNotifier3D");
	ClassDB::add_compatibility_class("VisualServer", "RenderingServer");
	ClassDB::add_compatibility_class("World", "World3D");

	// VisualShader classes.
	ClassDB::add_compatibility_class("VisualShaderNodeScalarConstant", "VisualShaderNodeFloatConstant");
	ClassDB::add_compatibility_class("VisualShaderNodeScalarFunc", "VisualShaderNodeFloatFunc");
	ClassDB::add_compatibility_class("VisualShaderNodeScalarOp", "VisualShaderNodeFloatOp");
	ClassDB::add_compatibility_class("VisualShaderNodeScalarClamp", "VisualShaderNodeClamp");
	ClassDB::add_compatibility_class("VisualShaderNodeVectorClamp", "VisualShaderNodeClamp");
	ClassDB::add_compatibility_class("VisualShaderNodeScalarInterp", "VisualShaderNodeMix");
	ClassDB::add_compatibility_class("VisualShaderNodeVectorInterp", "VisualShaderNodeMix");
	ClassDB::add_compatibility_class("VisualShaderNodeVectorScalarMix", "VisualShaderNodeMix");
	ClassDB::add_compatibility_class("VisualShaderNodeScalarSmoothStep", "VisualShaderNodeSmoothStep");
	ClassDB::add_compatibility_class("VisualShaderNodeVectorSmoothStep", "VisualShaderNodeSmoothStep");
	ClassDB::add_compatibility_class("VisualShaderNodeVectorScalarSmoothStep", "VisualShaderNodeSmoothStep");
	ClassDB::add_compatibility_class("VisualShaderNodeVectorScalarStep", "VisualShaderNodeStep");
	ClassDB::add_compatibility_class("VisualShaderNodeScalarSwitch", "VisualShaderNodeSwitch");
	ClassDB::add_compatibility_class("VisualShaderNodeScalarTransformMult", "VisualShaderNodeTransformOp");
	ClassDB::add_compatibility_class("VisualShaderNodeScalarDerivativeFunc", "VisualShaderNodeDerivativeFunc");
	ClassDB::add_compatibility_class("VisualShaderNodeVectorDerivativeFunc", "VisualShaderNodeDerivativeFunc");

	ClassDB::add_compatibility_class("VisualShaderNodeBooleanUniform", "VisualShaderNodeBooleanParameter");
	ClassDB::add_compatibility_class("VisualShaderNodeColorUniform", "VisualShaderNodeColorParameter");
	ClassDB::add_compatibility_class("VisualShaderNodeScalarUniform", "VisualShaderNodeFloatParameter");
	ClassDB::add_compatibility_class("VisualShaderNodeCubeMapUniform", "VisualShaderNodeCubeMapParameter");
	ClassDB::add_compatibility_class("VisualShaderNodeTextureUniform", "VisualShaderNodeTexture2DParameter");
	ClassDB::add_compatibility_class("VisualShaderNodeTextureUniformTriplanar", "VisualShaderNodeTextureParameterTriplanar");
	ClassDB::add_compatibility_class("VisualShaderNodeTransformUniform", "VisualShaderNodeTransformParameter");
	ClassDB::add_compatibility_class("VisualShaderNodeVec3Uniform", "VisualShaderNodeVec3Parameter");
	ClassDB::add_compatibility_class("VisualShaderNodeUniform", "VisualShaderNodeParameter");
	ClassDB::add_compatibility_class("VisualShaderNodeUniformRef", "VisualShaderNodeParameterRef");

	// Renamed during 4.0 alpha, added to ease transition between alphas.
	ClassDB::add_compatibility_class("AudioStreamOGGVorbis", "AudioStreamOggVorbis");
	ClassDB::add_compatibility_class("AudioStreamSample", "AudioStreamWAV");
	ClassDB::add_compatibility_class("OGGPacketSequence", "OggPacketSequence");
	ClassDB::add_compatibility_class("StreamCubemap", "CompressedCubemap");
	ClassDB::add_compatibility_class("StreamCubemapArray", "CompressedCubemapArray");
	ClassDB::add_compatibility_class("StreamTexture2D", "CompressedTexture2D");
	ClassDB::add_compatibility_class("StreamTexture2DArray", "CompressedTexture2DArray");
	ClassDB::add_compatibility_class("StreamTexture3D", "CompressedTexture3D");
	ClassDB::add_compatibility_class("StreamTextureLayered", "CompressedTextureLayered");
	ClassDB::add_compatibility_class("VisualShaderNodeFloatUniform", "VisualShaderNodeFloatParameter");
#endif /* DISABLE_DEPRECATED */

	OS::get_singleton()->yield(); // may take time to init

	for (int i = 0; i < 20; i++) {
		GLOBAL_DEF_BASIC(vformat("%s/layer_%d", PNAME("layer_names/2d_render"), i + 1), "");
		GLOBAL_DEF_BASIC(vformat("%s/layer_%d", PNAME("layer_names/3d_render"), i + 1), "");
	}

	for (int i = 0; i < 32; i++) {
		GLOBAL_DEF_BASIC(vformat("%s/layer_%d", PNAME("layer_names/2d_physics"), i + 1), "");
		GLOBAL_DEF_BASIC(vformat("%s/layer_%d", PNAME("layer_names/2d_navigation"), i + 1), "");
		GLOBAL_DEF_BASIC(vformat("%s/layer_%d", PNAME("layer_names/3d_physics"), i + 1), "");
		GLOBAL_DEF_BASIC(vformat("%s/layer_%d", PNAME("layer_names/3d_navigation"), i + 1), "");
	}

	for (int i = 0; i < 32; i++) {
		GLOBAL_DEF_BASIC(vformat("%s/layer_%d", PNAME("layer_names/avoidance"), i + 1), "");
	}

	if (RenderingServer::get_singleton()) {
		// RenderingServer needs to exist for this to succeed.
		ColorPicker::init_shaders();
		GraphEdit::init_shaders();
	}

	SceneDebugger::initialize();

	OS::get_singleton()->benchmark_end_measure("Scene", "Register Types");
}

void unregister_scene_types() {
	OS::get_singleton()->benchmark_begin_measure("Scene", "Unregister Types");

	SceneDebugger::deinitialize();

	ResourceLoader::remove_resource_format_loader(resource_loader_texture_layered);
	resource_loader_texture_layered.unref();

	ResourceLoader::remove_resource_format_loader(resource_loader_texture_3d);
	resource_loader_texture_3d.unref();

	ResourceLoader::remove_resource_format_loader(resource_loader_stream_texture);
	resource_loader_stream_texture.unref();

	ResourceSaver::remove_resource_format_saver(resource_saver_text);
	resource_saver_text.unref();

	ResourceLoader::remove_resource_format_loader(resource_loader_text);
	resource_loader_text.unref();

	ResourceSaver::remove_resource_format_saver(resource_saver_shader);
	resource_saver_shader.unref();

	ResourceLoader::remove_resource_format_loader(resource_loader_shader);
	resource_loader_shader.unref();

	ResourceSaver::remove_resource_format_saver(resource_saver_shader_include);
	resource_saver_shader_include.unref();

	ResourceLoader::remove_resource_format_loader(resource_loader_shader_include);
	resource_loader_shader_include.unref();

	// StandardMaterial3D is not initialized when 3D is disabled, so it shouldn't be cleaned up either
#ifndef _3D_DISABLED
	BaseMaterial3D::finish_shaders();
	PhysicalSkyMaterial::cleanup_shader();
	PanoramaSkyMaterial::cleanup_shader();
	ProceduralSkyMaterial::cleanup_shader();
	FogMaterial::cleanup_shader();
#endif // _3D_DISABLED

	ParticleProcessMaterial::finish_shaders();
	CanvasItemMaterial::finish_shaders();
	ColorPicker::finish_shaders();
	GraphEdit::finish_shaders();
	SceneStringNames::free();

	OS::get_singleton()->benchmark_end_measure("Scene", "Unregister Types");
}

void register_scene_singletons() {
	OS::get_singleton()->benchmark_begin_measure("Scene", "Register Singletons");

	PMREGISTER_CLASS(ThemeDB);

	Engine::get_singleton()->add_singleton(Engine::Singleton("ThemeDB", ThemeDB::get_singleton()));

	OS::get_singleton()->benchmark_end_measure("Scene", "Register Singletons");
}
