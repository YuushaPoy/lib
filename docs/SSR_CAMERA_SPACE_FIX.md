# SSR reflection direction fix

The CustomBuffers mod only supplies the screen/depth textures. It does not choose which screen-space direction the shader samples.

In the KAMPANK RenderChunk fragment shader, `wp` is an absolute world-space position (`v_worldPos`), while `ViewPositionAndTime.xyz` is the camera's world-space position. Therefore `normalize(wp)` points from the world origin, not from the camera to the water fragment. That can make the reflection ray point in the wrong direction and sample objects on the wrong side.

In the SSR block, replace:

```glsl
vec3 ssrRd = normalize(wp);
```

with:

```glsl
vec3 ssrRd = normalize(wp - ViewPositionAndTime.xyz);
```

Keep the projection input in world space:

```glsl
vec4 ssrC = mul(u_viewProj, vec4(wp + ssrRf * SSR_JARAK, 1.0));
```

Do not subtract the camera position from `wp` in that projection expression. The projection matrix expects the same world-space position used by the vertex shader.

This is a shader-side correction, not something the CustomBuffers texture-copy hook can repair. The mod still needs to provide a valid current-frame `s_ScreenBuffer`; the ray direction determines which part of that image is reflected.
