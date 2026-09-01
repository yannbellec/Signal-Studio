/* ============ Fluid Simulation (gpu-io (Amanda Ghassaei)) trail=0: 60fps ============ */
(function() {
  const heroEl = document.querySelector('.hero');
  if (!heroEl) return;

  // ── CSS fallback: fires if WebGL fails or on mobile ─────────────────────
  function applyCSSFallback() {
    const canvas = document.getElementById('fluidCanvas');
    if (canvas) canvas.style.display = 'none';
    heroEl.classList.add('hero-css-bg');
  }

  if (typeof GPUIO === 'undefined') { applyCSSFallback(); return; }

  // ── Mobile: skip WebGL entirely, CSS hero instead ────────────────────────
  const IS_MOBILE = /Mobi|Android|iPhone|iPad|iPod|Touch/i.test(navigator.userAgent)
                 || window.innerWidth < 900
                 || ('ontouchstart' in window && window.innerWidth < 1024)
                 || window.matchMedia('(pointer: coarse)').matches
                 || window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  if (IS_MOBILE) { applyCSSFallback(); return; }

  const { GPUComposer, GPUProgram, GPULayer, SHORT, INT, FLOAT, HALF_FLOAT, REPEAT, NEAREST, LINEAR,
          WEBGL1, WEBGL2, GLSL1, GLSL3, isWebGL2Supported } = GPUIO;

  // ── ANGLE/D3D detection (Edge, Chrome on Windows use ANGLE which translates
  //    WebGL→D3D: FLOAT textures + LINEAR filter are non-native and slow on that path)
  function detectANGLE() {
    try {
      const testCanvas = document.createElement('canvas');
      const gl = testCanvas.getContext('webgl2') || testCanvas.getContext('webgl');
      if (!gl) return false;
      const dbg = gl.getExtension('WEBGL_debug_renderer_info');
      if (!dbg) return false;
      const renderer = gl.getParameter(dbg.UNMASKED_RENDERER_WEBGL).toUpperCase();
      return renderer.includes('ANGLE') || renderer.includes('D3D') || renderer.includes('DIRECT3D');
    } catch(e) { return false; }
  }
  const IS_ANGLE = detectANGLE();

  // Trail=0: particles are rendered with NO trail (instant fade)
  const TRAIL_LENGTH = 0;
  // B: reduce density + particle cap on ANGLE: fewer GPU draw calls
  const PARTICLE_DENSITY    = IS_ANGLE ? 0.065 : 0.1;
  const MAX_NUM_PARTICLES   = IS_ANGLE ? 55000 : 100000;
  const PARTICLE_LIFETIME   = 1000;
  const NUM_JACOBI_STEPS    = IS_ANGLE ? 2 : 3;   // one less pressure iteration on ANGLE
  const PRESSURE_CALC_ALPHA = -1;
  const PRESSURE_CALC_BETA  = 0.25;
  const NUM_RENDER_STEPS    = 3;
  // B: coarser velocity grid on ANGLE: smaller textures = fewer texel fetches
  const VELOCITY_SCALE_FACTOR = IS_ANGLE ? 12 : 8;
  const MAX_VELOCITY        = 30;
  const TOUCH_FORCE_SCALE   = 2;
  const POSITION_NUM_COMPONENTS = 4;

  // C: use HALF_FLOAT for simulation textures: natively supported by D3D/Metal,
  //    avoids the ANGLE fallback shader path that FLOAT requires.
  //    Particle *positions* stay FLOAT. They need full precision to avoid jitter.
  const SIM_FLOAT = HALF_FLOAT;   // velocity, divergence, pressure, trails
  const POS_FLOAT = FLOAT;        // particle positions: precision-sensitive

  // Create canvas and attach to hero-bg
  const canvas = document.getElementById('fluidCanvas');
  canvas.style.position = 'absolute';
  canvas.style.inset = '0';
  canvas.style.width = '100%';
  canvas.style.height = '100%';
  // Set actual pixel dimensions immediately (avoids browser upscale blur)
  // Sized to the pane the canvas lives in, not the viewport.
  function boxSize() {
    var r = canvas.getBoundingClientRect();
    return [Math.max(320, Math.round(r.width)), Math.max(200, Math.round(r.height))];
  }
  var _b0 = boxSize();
  canvas.width = _b0[0];
  canvas.height = _b0[1];

  function calcNumParticles(w, h) {
    return Math.min(Math.ceil(w * h * PARTICLE_DENSITY), MAX_NUM_PARTICLES);
  }

  // B: on ANGLE, prefer WEBGL1: D3D11 path is more mature than D3D12
  const useWebGL2 = isWebGL2Supported() && !IS_ANGLE;
  const contextID   = useWebGL2 ? WEBGL2 : WEBGL1;
  const glslVersion = useWebGL2 ? GLSL3  : GLSL1;

  const composer = new GPUComposer({
    canvas, contextID, glslVersion,
    contextAttributes: {
      powerPreference: 'high-performance',
      antialias: false,
      alpha: false,
      depth: false,
      stencil: false,
      preserveDrawingBuffer: false,
    },
  });

  let width = canvas.clientWidth || _b0[0];
  let height = canvas.clientHeight || _b0[1];
  let NUM_PARTICLES = calcNumParticles(width, height);

  const velocityState = new GPULayer(composer, {
    name: 'velocity',
    dimensions: [Math.ceil(width / VELOCITY_SCALE_FACTOR), Math.ceil(height / VELOCITY_SCALE_FACTOR)],
    type: SIM_FLOAT, filter: LINEAR, numComponents: 2, wrapX: REPEAT, wrapY: REPEAT, numBuffers: 2,
  });
  const divergenceState = new GPULayer(composer, {
    name: 'divergence',
    dimensions: [velocityState.width, velocityState.height],
    type: SIM_FLOAT, filter: NEAREST, numComponents: 1, wrapX: REPEAT, wrapY: REPEAT,
  });
  const pressureState = new GPULayer(composer, {
    name: 'pressure',
    dimensions: [velocityState.width, velocityState.height],
    type: SIM_FLOAT, filter: NEAREST, numComponents: 1, wrapX: REPEAT, wrapY: REPEAT, numBuffers: 2,
  });
  const particlePositionState = new GPULayer(composer, {
    name: 'position', dimensions: NUM_PARTICLES,
    type: POS_FLOAT, numComponents: POSITION_NUM_COMPONENTS, numBuffers: 2,
  });
  const particleInitialState = new GPULayer(composer, {
    name: 'initialPosition', dimensions: NUM_PARTICLES,
    type: POS_FLOAT, numComponents: POSITION_NUM_COMPONENTS, numBuffers: 1,
  });
  const particleAgeState = new GPULayer(composer, {
    name: 'age', dimensions: NUM_PARTICLES,
    type: SHORT, numComponents: 1, numBuffers: 2,
  });
  const trailState = new GPULayer(composer, {
    name: 'trails', dimensions: [width, height],
    type: SIM_FLOAT, filter: NEAREST, numComponents: 1, numBuffers: 2,
  });

  const advection = new GPUProgram(composer, {
    name: 'advection',
    fragmentShader: `
    in vec2 v_uv;
    uniform sampler2D u_state;
    uniform sampler2D u_velocity;
    uniform vec2 u_dimensions;
    out vec2 out_state;
    void main() {
      out_state = texture(u_state, v_uv - texture(u_velocity, v_uv).xy / u_dimensions).xy;
    }`,
    uniforms: [
      { name: 'u_state', value: 0, type: INT },
      { name: 'u_velocity', value: 1, type: INT },
      { name: 'u_dimensions', value: [width, height], type: FLOAT },
    ],
  });

  const divergence2D = new GPUProgram(composer, {
    name: 'divergence2D',
    fragmentShader: `
    in vec2 v_uv;
    uniform sampler2D u_vectorField;
    uniform vec2 u_pxSize;
    out float out_divergence;
    void main() {
      float n = texture(u_vectorField, v_uv + vec2(0, u_pxSize.y)).y;
      float s = texture(u_vectorField, v_uv - vec2(0, u_pxSize.y)).y;
      float e = texture(u_vectorField, v_uv + vec2(u_pxSize.x, 0)).x;
      float w = texture(u_vectorField, v_uv - vec2(u_pxSize.x, 0)).x;
      out_divergence = 0.5 * (e - w + n - s);
    }`,
    uniforms: [
      { name: 'u_vectorField', value: 0, type: INT },
      { name: 'u_pxSize', value: [1 / velocityState.width, 1 / velocityState.height], type: FLOAT },
    ],
  });

  const jacobi = new GPUProgram(composer, {
    name: 'jacobi',
    fragmentShader: `
    in vec2 v_uv;
    uniform float u_alpha;
    uniform float u_beta;
    uniform vec2 u_pxSize;
    uniform sampler2D u_previousState;
    uniform sampler2D u_divergence;
    out vec4 out_jacobi;
    void main() {
      vec4 n = texture(u_previousState, v_uv + vec2(0, u_pxSize.y));
      vec4 s = texture(u_previousState, v_uv - vec2(0, u_pxSize.y));
      vec4 e = texture(u_previousState, v_uv + vec2(u_pxSize.x, 0));
      vec4 w = texture(u_previousState, v_uv - vec2(u_pxSize.x, 0));
      vec4 d = texture(u_divergence, v_uv);
      out_jacobi = (n + s + e + w + u_alpha * d) * u_beta;
    }`,
    uniforms: [
      { name: 'u_alpha', value: PRESSURE_CALC_ALPHA, type: FLOAT },
      { name: 'u_beta', value: PRESSURE_CALC_BETA, type: FLOAT },
      { name: 'u_pxSize', value: [1 / velocityState.width, 1 / velocityState.height], type: FLOAT },
      { name: 'u_previousState', value: 0, type: INT },
      { name: 'u_divergence', value: 1, type: INT },
    ],
  });

  const gradientSubtraction = new GPUProgram(composer, {
    name: 'gradientSubtraction',
    fragmentShader: `
    in vec2 v_uv;
    uniform vec2 u_pxSize;
    uniform sampler2D u_scalarField;
    uniform sampler2D u_vectorField;
    out vec2 out_result;
    void main() {
      float n = texture(u_scalarField, v_uv + vec2(0, u_pxSize.y)).r;
      float s = texture(u_scalarField, v_uv - vec2(0, u_pxSize.y)).r;
      float e = texture(u_scalarField, v_uv + vec2(u_pxSize.x, 0)).r;
      float w = texture(u_scalarField, v_uv - vec2(u_pxSize.x, 0)).r;
      out_result = texture(u_vectorField, v_uv).xy - 0.5 * vec2(e - w, n - s);
    }`,
    uniforms: [
      { name: 'u_pxSize', value: [1 / velocityState.width, 1 / velocityState.height], type: FLOAT },
      { name: 'u_scalarField', value: 0, type: INT },
      { name: 'u_vectorField', value: 1, type: INT },
    ],
  });

  const renderParticles = new GPUProgram(composer, {
    name: 'renderParticles',
    fragmentShader: `
    #define FADE_TIME 0.1
    in vec2 v_uv;
    in vec2 v_uv_position;
    uniform isampler2D u_ages;
    uniform sampler2D u_velocity;
    out float out_state;
    void main() {
      float ageFraction = float(texture(u_ages, v_uv_position).x) / ${PARTICLE_LIFETIME.toFixed(1)};
      float opacity = mix(0.0, 1.0, min(ageFraction * 10.0, 1.0)) * mix(1.0, 0.0, max(ageFraction * 10.0 - 90.0, 0.0));
      vec2 velocity = texture(u_velocity, v_uv).xy;
      float multiplier = clamp(dot(velocity, velocity) * 0.05 + 0.7, 0.0, 1.0);
      out_state = opacity * multiplier;
    }`,
    uniforms: [
      { name: 'u_ages', value: 0, type: INT },
      { name: 'u_velocity', value: 1, type: INT },
    ],
  });

  const ageParticles = new GPUProgram(composer, {
    name: 'ageParticles',
    fragmentShader: `
    in vec2 v_uv;
    uniform isampler2D u_ages;
    out int out_age;
    void main() {
      int age = texture(u_ages, v_uv).x + 1;
      out_age = stepi(age, ${PARTICLE_LIFETIME}) * age;
    }`,
    uniforms: [{ name: 'u_ages', value: 0, type: INT }],
  });

  const advectParticles = new GPUProgram(composer, {
    name: 'advectParticles',
    fragmentShader: `
    in vec2 v_uv;
    uniform vec2 u_dimensions;
    uniform sampler2D u_positions;
    uniform sampler2D u_velocity;
    uniform isampler2D u_ages;
    uniform sampler2D u_initialPositions;
    out vec4 out_position;
    void main() {
      vec4 positionData = texture(u_positions, v_uv);
      vec2 absolute = positionData.rg;
      vec2 displacement = positionData.ba;
      vec2 position = absolute + displacement;
      vec2 pxSize = 1.0 / u_dimensions;
      vec2 velocity1 = texture(u_velocity, position * pxSize).xy;
      vec2 halfStep = position + velocity1 * 0.5 * ${(1 / NUM_RENDER_STEPS).toFixed(6)};
      vec2 velocity2 = texture(u_velocity, halfStep * pxSize).xy;
      displacement += velocity2 * ${(1 / NUM_RENDER_STEPS).toFixed(6)};
      float shouldMerge = step(20.0, dot(displacement, displacement));
      absolute = mod(absolute + shouldMerge * displacement + u_dimensions, u_dimensions);
      displacement *= (1.0 - shouldMerge);
      int shouldReset = stepi(texture(u_ages, v_uv).x, 1);
      out_position = mix(vec4(absolute, displacement), texture(u_initialPositions, v_uv), float(shouldReset));
    }`,
    uniforms: [
      { name: 'u_positions', value: 0, type: INT },
      { name: 'u_velocity', value: 1, type: INT },
      { name: 'u_ages', value: 2, type: INT },
      { name: 'u_initialPositions', value: 3, type: INT },
      { name: 'u_dimensions', value: [width, height], type: FLOAT },
    ],
  });

  // trail=0: u_increment = -1/TRAIL_LENGTH. With TRAIL_LENGTH=0 we use a very large negative
  // value so the trail buffer is cleared to 0 every frame (instant fade = no trail)
  const fadeTrails = new GPUProgram(composer, {
    name: 'fadeTrails',
    fragmentShader: `
    in vec2 v_uv;
    uniform sampler2D u_image;
    uniform float u_increment;
    out float out_color;
    void main() {
      out_color = max(texture(u_image, v_uv).x + u_increment, 0.0);
    }`,
    uniforms: [
      { name: 'u_image', value: 0, type: INT },
      { name: 'u_increment', value: -1.0, type: FLOAT },  // trail=0: clear each frame
    ],
  });

  // Original colours from the repo: background #faebd7 (antiquewhite), particles dark navy
  const renderTrails = new GPUProgram(composer, {
    name: 'renderTrails',
    fragmentShader: `
    in vec2 v_uv;
    uniform sampler2D u_trailState;
    out vec4 out_color;
    void main() {
      vec3 background = vec3(0.98, 0.922, 0.843);
      vec3 particle = vec3(0.0, 0.0, 0.2);
      out_color = vec4(mix(background, particle, texture(u_trailState, v_uv).x), 1.0);
    }`,
    uniforms: [{ name: 'u_trailState', value: 0, type: INT }],
  });

  const touch = new GPUProgram(composer, {
    name: 'touch',
    fragmentShader: `
    in vec2 v_uv;
    in vec2 v_uv_local;
    uniform sampler2D u_velocity;
    uniform vec2 u_vector;
    out vec2 out_velocity;
    void main() {
      vec2 radialVec = (v_uv_local * 2.0 - 1.0);
      float radiusSq = dot(radialVec, radialVec);
      vec2 velocity = texture(u_velocity, v_uv).xy + (1.0 - radiusSq) * u_vector * ${TOUCH_FORCE_SCALE.toFixed(1)};
      float velocityMag = length(velocity);
      out_velocity = velocity / velocityMag * min(velocityMag, ${MAX_VELOCITY.toFixed(1)});
    }`,
    uniforms: [
      { name: 'u_velocity', value: 0, type: INT },
      { name: 'u_vector', value: [0, 0], type: FLOAT },
    ],
  });

  function initParticles(w, h) {
    NUM_PARTICLES = calcNumParticles(w, h);
    const positions = new Float32Array(NUM_PARTICLES * 4);
    for (let i = 0; i < NUM_PARTICLES; i++) {
      positions[POSITION_NUM_COMPONENTS * i]     = Math.random() * w;
      positions[POSITION_NUM_COMPONENTS * i + 1] = Math.random() * h;
    }
    particlePositionState.resize(NUM_PARTICLES, positions);
    particleInitialState.resize(NUM_PARTICLES, positions);
    const ages = new Int16Array(NUM_PARTICLES);
    for (let i = 0; i < NUM_PARTICLES; i++) ages[i] = Math.round(Math.random() * PARTICLE_LIFETIME);
    particleAgeState.resize(NUM_PARTICLES, ages);
  }

  function onResize() {
    var _b = boxSize();
    width = _b[0];
    height = _b[1];
    canvas.width = width;
    canvas.height = height;
    composer.resize([width, height]);
    const vDim = [Math.ceil(width / VELOCITY_SCALE_FACTOR), Math.ceil(height / VELOCITY_SCALE_FACTOR)];
    velocityState.resize(vDim);
    divergenceState.resize(vDim);
    pressureState.resize(vDim);
    trailState.resize([width, height]);
    advection.setUniform('u_dimensions', [width, height]);
    advectParticles.setUniform('u_dimensions', [width, height]);
    const vPx = [1 / vDim[0], 1 / vDim[1]];
    divergence2D.setUniform('u_pxSize', vPx);
    jacobi.setUniform('u_pxSize', vPx);
    gradientSubtraction.setUniform('u_pxSize', vPx);
    initParticles(width, height);
  }
  onResize();
  window.addEventListener('resize', onResize);
  if (window.ResizeObserver) {
    var _ro = new ResizeObserver(function () { onResize(); });
    _ro.observe(canvas.parentElement || canvas);
  }

  function loop() {
    // Navier-Stokes
    composer.step({ program: advection, input: [velocityState, velocityState], output: velocityState });
    composer.step({ program: divergence2D, input: velocityState, output: divergenceState });
    for (let i = 0; i < NUM_JACOBI_STEPS; i++) {
      composer.step({ program: jacobi, input: [pressureState, divergenceState], output: pressureState });
    }
    composer.step({ program: gradientSubtraction, input: [pressureState, velocityState], output: velocityState });

    // Particles
    composer.step({ program: ageParticles, input: particleAgeState, output: particleAgeState });
    composer.step({ program: fadeTrails, input: trailState, output: trailState });
    for (let i = 0; i < NUM_RENDER_STEPS; i++) {
      composer.step({
        program: advectParticles,
        input: [particlePositionState, velocityState, particleAgeState, particleInitialState],
        output: particlePositionState,
      });
      composer.drawLayerAsPoints({
        layer: particlePositionState,
        program: renderParticles,
        input: [particleAgeState, velocityState],
        output: trailState,
        wrapX: true, wrapY: true,
      });
    }
    composer.step({ program: renderTrails, input: trailState });
  }

  // Pointer interaction: listen on hero, map coords to canvas
  const activeTouches = {};
  function onPointerMove(e) {
    const rect = canvas.getBoundingClientRect();
    const x = e.clientX;
    const y = e.clientY;
    const id = e.pointerId;
    if (activeTouches[id] === undefined) {
      activeTouches[id] = { current: [x, y] };
      return;
    }
    activeTouches[id].last = activeTouches[id].current;
    activeTouches[id].current = [x, y];
    const { current, last } = activeTouches[id];
    if (current[0] === last[0] && current[1] === last[1]) return;
    touch.setUniform('u_vector', [current[0] - last[0], -(current[1] - last[1])]);
    composer.stepSegment({
      program: touch,
      input: velocityState,
      output: velocityState,
      position1: [current[0], canvas.clientHeight - current[1]],
      position2: [last[0], canvas.clientHeight - last[1]],
      thickness: 30,
      endCaps: true,
    });
  }
  function onPointerStop(e) { delete activeTouches[e.pointerId]; }

  heroEl.addEventListener('pointermove', onPointerMove);
  heroEl.addEventListener('pointerup', onPointerStop);
  heroEl.addEventListener('pointerout', onPointerStop);
  heroEl.addEventListener('pointercancel', onPointerStop);

  // Pause when off-screen: IntersectionObserver is zero-cost when not firing
  let heroVisible = true;
  if ('IntersectionObserver' in window) {
    new IntersectionObserver(([e]) => { heroVisible = e.isIntersecting; }, { threshold: 0 }).observe(heroEl);
  }

  // Core render loop: requestAnimationFrame runs at native display rate (60/120fps)
  // No composer.tick(). It calls gl.flush() internally which causes a CPU sync stall.
  // We run the simulation steps directly, letting the driver batch GPU commands optimally.
  let rafId;
  function tick() {
    rafId = requestAnimationFrame(tick);
    if (!heroVisible) return;
    loop();
  }
  tick();
})();
