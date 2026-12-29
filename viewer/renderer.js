const commonShader = `#version 300 es
precision highp float;
const vec3 L = normalize(vec3(-0.72, 1.0, 0.45));
const vec3 R = normalize(cross(vec3(0,1,0), L));
const vec3 U = cross(L,R);
vec3 sun(vec3 p){
    return vec3(dot(R,p)/31.,dot(U,p)/31.,-dot(L,p)/55.);
}
`;
const instanceInput = `
layout(location=0) in vec3 v;
layout(location=1) in vec3 n;
layout(location=2) in vec4 X;
layout(location=3) in vec4 Y;
layout(location=4) in vec4 Z;
layout(location=5) in vec4 P;
vec3 world(){ return mat3(X.xyz,Y.xyz,Z.xyz)*v+P.xyz; }
`;
const maskVS =
  commonShader +
  instanceInput +
  `
void main(){gl_Position=vec4(sun(world()),1.);}
`;
const litVS =
  commonShader +
  instanceInput +
  `
uniform mat4 vp;
uniform vec3 eye;
out vec3 point, normal, local;
flat out vec3 color;
flat out float finish;
void main(){
    local=v;
    point=world();
    normal=normalize(n.x*normalize(X.xyz)+n.y*normalize(Y.xyz)+n.z*normalize(Z.xyz));
    color=vec3(X.w,Y.w,Z.w);
    finish=P.w;
    gl_Position=vp*vec4(point,1.);
    // Hide foliage immediately in front of the camera. Keep its cast shadow.
    if (P.w==6. && distance(eye,P.xyz)<5.4) gl_Position=vec4(2.,2.,2.,1.);
    if (P.w==3. && distance(eye,P.xyz)<3.05) gl_Position=vec4(2.,2.,2.,1.);
}
`;
const litFS =
  commonShader +
  `
precision highp sampler2DShadow;
in vec3 point,normal,local;
flat in vec3 color;
flat in float finish;
uniform vec3 eye;
uniform sampler2DShadow depthAtlas;
uniform float texel;
uniform float clock;
uniform int paint;
out vec4 frag;
float lighting(vec3 N) {
    vec3 uv=sun(point+N*.024)*.5+.5;
    float edge=smoothstep(.465,.497,max(abs(uv.x-.5),abs(uv.y-.5)));
    if(edge>=1.) return 1.;
    float a=.82*texel;
    uv.z-=.00038;
    float weight=texture(depthAtlas,uv+vec3(-a,-a,0))+texture(depthAtlas,uv+vec3(a,-a,0))+
                 texture(depthAtlas,uv+vec3(-a,a,0))+texture(depthAtlas,uv+vec3(a,a,0));
    return mix(.25*weight,1.,edge);
}
float hash(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx)*vec3(.1031,.11369,.13787));
    p3 += dot(p3,p3.yzx+19.19);
    return fract((p3.x+p3.y)*p3.z);
}
float line(float x, float w) {
    float aa=max(.001,fwidth(x)*.6);
    return 1.-smoothstep(w-aa,w+aa,abs(x));
}
vec3 floorPaint() {
    vec2 xz=point.xz;
    float d=length(xz);
    vec2 tile=vec2(.8*xz.x+.6*xz.y,.6*xz.x-.8*xz.y);
    tile=tile/vec2(1.52,.76);
    tile.x+=.5*mod(floor(tile.y),2.);
    vec2 a=abs(fract(tile)-.5);
    float joint=smoothstep(.488-max(fwidth(tile.x)*.3,.001),.5,a.x)
               +smoothstep(.482-max(fwidth(tile.y)*.3,.001),.5,a.y);
    vec3 stone=mix(vec3(.775,.746,.71),vec3(.91,.881,.818),hash(floor(tile)));
    stone-=.075*joint*(1.-smoothstep(18.,38.,length(point-eye)));
    vec3 slate=vec3(.31,.438,.45);
    float dark=line(d-4.56,.125)+line(d-5.02,.032)+line(d-12.42,.045)+line(d-12.87,.045)
             +line(d-21.94,.11)+line(d-22.26,.042);
    stone=mix(stone,slate,clamp(dark,0.,1.));
    stone=mix(stone,vec3(.77,.58,.382),line(d-12.645,.127));
    if(d>22.95)stone*=vec3(.78,.82,.84);
    if(d>26.8)stone*=.57;
    return stone;
}
void main(){
    vec3 N=normalize(normal);
    vec3 V=normalize(eye-point);
    float dist=length(eye-point);
    vec3 base=color;
    float gloss=0.;
    if(finish==1.)base=floorPaint();
    if(finish==2.){
        float t=clock;
        float ripple=sin(point.x*15.+t*2.)*.046+sin(point.z*21.+t*4.)*.039;
        base+=vec3(ripple*.48,ripple,ripple);
        N=normalize(N+vec3(ripple*1.87,0.,ripple*2.6));
        gloss=.56;
    }
    if(finish==3.)gloss=.52;
    if(finish==4.&&fract(local.x*15.+.19)<.36)base=vec3(1.,.966,.879);
    if(finish==5.){base+=.095*local.y;gloss=.17;}
    if(paint==1 && finish==0.)base=min(base*1.09,vec3(1.));
    float direct=max(0.,dot(N,L));
    float sh=lighting(N);
    float ambient=clamp(.5+N.y*.5,0.,1.);
    vec3 hemi=mix(vec3(.60,.529,.49),vec3(.76,.819,.95),ambient);
    vec3 c=base*(hemi*.859+vec3(.53,.465,.347)*direct*sh);
    c+=vec3(.058,.062,.086)*(1.-direct*sh);
    c+=vec3(.065,.052,.043)*max(0.,dot(N,vec3(.74,.10,-.43)));
    c+=vec3(1.,.93,.82)*gloss*sh*pow(max(0.,dot(normalize(V+L),N)),42.);
    c+=vec3(.14,.207,.26)*gloss*pow(1.-max(0.,dot(N,V)),3.);
    if(finish!=1.) c*=.885+.115*smoothstep(0.,.65,point.y);
    float fog=clamp((dist-10.)*.0094,0.,.66);
    fog=pow(fog,1.58);
    c=mix(c,vec3(.82,.891,.962),fog);
    frag=vec4(clamp((c-.46)*1.066+.46,0.,1.),1.);
}
`;
const contactFS =
  commonShader +
  `
in vec3 local;
flat in vec3 color;
out vec4 frag;
void main(){
    vec2 p=local.xz*2.;
    float weight=max(1.-dot(p,p),0.);
    frag=vec4(.118,.139,.193,weight*weight*color.b);
}
`;

function createRenderer(gl, api) {
  function program(vs, fs) {
    let p = gl.createProgram();
    for (const [type, source] of [
      [gl.VERTEX_SHADER, vs],
      [gl.FRAGMENT_SHADER, fs],
    ]) {
      let s = gl.createShader(type);
      gl.shaderSource(s, source);
      gl.compileShader(s);
      if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw Error(gl.getShaderInfoLog(s));
      gl.attachShader(p, s);
      gl.deleteShader(s);
    }
    gl.linkProgram(p);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS)) throw Error(gl.getProgramInfoLog(p));
    return p;
  }
  const lit = program(litVS, litFS);
  const shadow = program(maskVS, commonShader + 'void main(){}');
  const contact = program(litVS, contactFS);
  const uniform = (p, key) => gl.getUniformLocation(p, key);
  const uniforms = ['vp', 'eye', 'texel', 'clock', 'paint'].map((key) => uniform(lit, key));
  const contactMatrix = uniform(contact, 'vp');
  function newBuffer(type, data, usage = gl.STATIC_DRAW) {
    const b = gl.createBuffer();
    gl.bindBuffer(type, b);
    gl.bufferData(type, data, usage);
    return b;
  }
  function instanceData(fixed, i, n) {
    return new Float32Array(api.memory.buffer, api.batch(fixed, i), 16 * n);
  }
  const meshes = [];
  for (let i = 0; i < 7; i++) {
    const { vertices, indices } = makeMesh(i);
    const geometry = newBuffer(gl.ARRAY_BUFFER, vertices);
    const elements = newBuffer(gl.ELEMENT_ARRAY_BUFFER, indices);
    const batch = { length: indices.length, layers: [] };
    for (let fixed = 0; fixed <= 1; ++fixed) {
      const vao = gl.createVertexArray();
      gl.bindVertexArray(vao);
      gl.bindBuffer(gl.ARRAY_BUFFER, geometry);
      for (let j = 0; j < 2; j++) {
        gl.enableVertexAttribArray(j);
        gl.vertexAttribPointer(j, 3, gl.FLOAT, false, 24, 12 * j);
      }
      gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, elements);
      const count = api.sizeOfBatch(fixed, i);
      const instances = newBuffer(
        gl.ARRAY_BUFFER,
        instanceData(fixed, i, count),
        fixed ? gl.STATIC_DRAW : gl.STREAM_DRAW,
      );
      for (let j = 2; j < 6; j++) {
        gl.enableVertexAttribArray(j);
        gl.vertexAttribPointer(j, 4, gl.FLOAT, false, 64, 16 * (j - 2));
        gl.vertexAttribDivisor(j, 1);
      }
      batch.layers[fixed] = { vao, count, instances };
      gl.bindVertexArray(null);
    }
    meshes.push(batch);
  }
  const resolution = Math.min(gl.getParameter(gl.MAX_TEXTURE_SIZE), 2048);
  const depth = gl.createTexture();
  gl.bindTexture(gl.TEXTURE_2D, depth);
  gl.texImage2D(
    gl.TEXTURE_2D,
    0,
    gl.DEPTH_COMPONENT24,
    resolution,
    resolution,
    0,
    gl.DEPTH_COMPONENT,
    gl.UNSIGNED_INT,
    null,
  );
  for (const [key, val] of [
    [gl.TEXTURE_MIN_FILTER, gl.LINEAR],
    [gl.TEXTURE_MAG_FILTER, gl.LINEAR],
    [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE],
    [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE],
    [gl.TEXTURE_COMPARE_MODE, gl.COMPARE_REF_TO_TEXTURE],
    [gl.TEXTURE_COMPARE_FUNC, gl.LEQUAL],
  ])
    gl.texParameteri(gl.TEXTURE_2D, key, val);
  const fbo = gl.createFramebuffer();
  gl.bindFramebuffer(gl.FRAMEBUFFER, fbo);
  gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, depth, 0);
  gl.drawBuffers([gl.NONE]);
  gl.readBuffer(gl.NONE);
  if (gl.checkFramebufferStatus(gl.FRAMEBUFFER) !== gl.FRAMEBUFFER_COMPLETE)
    throw Error('Shadow buffer unavailable');
  gl.bindFramebuffer(gl.FRAMEBUFFER, null);
  gl.enable(gl.DEPTH_TEST);
  gl.enable(gl.CULL_FACE);
  gl.clearColor(0.766, 0.877, 0.988, 1);
  function draw(ids) {
    for (let i of ids) {
      const batch = meshes[i];
      for (const l of batch.layers)
        if (l.count) {
          gl.bindVertexArray(l.vao);
          gl.drawElementsInstanced(gl.TRIANGLES, batch.length, gl.UNSIGNED_SHORT, 0, l.count);
        }
    }
  }
  return (data, tint) => {
    for (let i = 0; i < meshes.length; ++i) {
      const layer = meshes[i].layers[0];
      layer.count = api.sizeOfBatch(0, i);
      if (layer.count === 0) continue;
      gl.bindBuffer(gl.ARRAY_BUFFER, layer.instances);
      gl.bufferData(gl.ARRAY_BUFFER, instanceData(0, i, layer.count), gl.STREAM_DRAW);
    }
    gl.bindFramebuffer(gl.FRAMEBUFFER, fbo);
    gl.viewport(0, 0, resolution, resolution);
    gl.clear(gl.DEPTH_BUFFER_BIT);
    gl.useProgram(shadow);
    draw([0, 1, 2, 3, 6]);
    gl.bindFramebuffer(gl.FRAMEBUFFER, null);
    gl.viewport(0, 0, gl.drawingBufferWidth, gl.drawingBufferHeight);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    gl.useProgram(lit);
    gl.uniformMatrix4fv(uniforms[0], false, data.subarray(0, 16));
    gl.uniform3fv(uniforms[1], data.subarray(16, 19));
    gl.uniform1f(uniforms[2], 1 / resolution);
    gl.uniform1f(uniforms[3], data[23] / 60);
    gl.uniform1i(uniforms[4], Number(tint));
    draw([0, 1, 2, 3, 4, 6]);
    gl.enable(gl.BLEND);
    gl.depthMask(false);
    gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
    gl.useProgram(contact);
    gl.uniformMatrix4fv(contactMatrix, false, data.subarray(0, 16));
    draw([5]);
    gl.disable(gl.BLEND);
    gl.depthMask(true);
    gl.bindVertexArray(null);
  };
}
