#version 450

layout(set = 0, binding = 0) uniform sampler2D u_tex;

layout(location = 0) in vec2 f_uv;
layout(location = 1) in vec4 f_color;

layout(location = 0) out vec4 outColor;


float random (vec2 st) {
    return fract(sin(dot(st.xy, vec2(12.9898,78.233))) * 43758.5453123);
}

void main() {



  vec4 baseTex = texture(u_tex, f_uv);


  if (baseTex.a < 0.1) discard;


  vec2 dist = f_uv - 0.5;
  float aberrationStrength = 0.005 * dot(dist, dist);


  vec4 sampleR = texture(u_tex, f_uv + aberrationStrength);
  vec4 sampleG = baseTex;
  vec4 sampleB = texture(u_tex, f_uv - aberrationStrength);


  float minAlpha = min(min(sampleR.a, sampleG.a), sampleB.a);


  vec4 texColor;
  if (minAlpha < 0.1) {
    texColor = baseTex;
  } else {
    texColor = vec4(sampleR.r, sampleG.g, sampleB.b, baseTex.a);
  }







  bool isDeadCardColor = (f_color.r > 0.30 && f_color.r < 0.38) &&
                         (abs(f_color.r - f_color.g) < 0.05) &&
                         (abs(f_color.r - f_color.b) < 0.05);

  if (isDeadCardColor) {

      float noise = random(f_uv * 20.0);


      float holeThreshold = 0.4;
      float edgeThreshold = 0.45;

      if (noise < holeThreshold) {
          discard;
      } else if (noise < edgeThreshold) {

          texColor.rgb = vec3(0.8, 0.3, 0.0);
      } else {

          float gray = dot(texColor.rgb, vec3(0.299, 0.587, 0.114));
          texColor.rgb = vec3(gray * 0.3);
      }
  } else {

     texColor = texColor * f_color;
  }


  float d = length(f_uv - 0.5);
  float vignette = smoothstep(0.8, 0.3, d);

  outColor = texColor;
  outColor.rgb *= vignette;
}
