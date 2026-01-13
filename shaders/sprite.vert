#version 450

layout(location = 0) in vec2 v_pos;
layout(location = 1) in vec2 v_uv;

layout(location = 2) in vec4 i_posSize;
layout(location = 3) in vec4 i_rot;
layout(location = 4) in vec4 i_uvRect;
layout(location = 5) in vec4 i_color;

layout(push_constant) uniform Push {
  vec4 screen;
} pc;

layout(location = 0) out vec2 f_uv;
layout(location = 1) out vec4 f_color;

void main() {

  vec2 p = v_pos;


  float a = i_rot.x;
  if (a != 0.0) {
    vec2 c = vec2(0.5, 0.5);
    vec2 q = p - c;
    float s = sin(a), coss = cos(a);
    q = vec2(q.x * coss - q.y * s, q.x * s + q.y * coss);
    p = q + c;
  }


  vec2 world = i_posSize.xy + p * i_posSize.zw;


  vec2 ndc = vec2(
    (world.x / pc.screen.x) * 2.0 - 1.0,
    1.0 - (world.y / pc.screen.y) * 2.0
  );

  gl_Position = vec4(ndc, 0.0, 1.0);


  vec2 uv01 = v_uv;
  vec2 uv = mix(i_uvRect.xy, i_uvRect.zw, uv01);

  f_uv = uv;
  f_color = i_color;
}
