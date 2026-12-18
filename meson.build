project('thorvg',
        'cpp',
        default_options : ['buildtype=debugoptimized', 'b_sanitize=none', 'werror=false', 'optimization=3', 'cpp_std=c++14'],
        version : '1.2.0',
        license : 'MIT')

v_array = meson.project_version().split('.')
vmaj = v_array[0]

config_h = configuration_data()

src_dir = '/'.join(meson.current_source_dir().split('\\'))
add_project_arguments('-DTEST_DIR="@0@/test/resources"'.format(src_dir),
                      language : 'cpp')

config_h.set_quoted('THORVG_VERSION_STRING', meson.project_version())

# Multi-Tasking
if get_option('threads')
  config_h.set10('THORVG_THREAD_SUPPORT', true)
endif

# Allocator
if get_option('allocator')
  config_h.set10('THORVG_ALLOCATOR_SUPPORT', true)
endif

# Engines
all_engines = get_option('engines').contains('all')

cpu_engine = false
if all_engines or get_option('engines').contains('cpu')
    cpu_engine = true
    config_h.set10('THORVG_CPU_ENGINE_SUPPORT', true)
endif

gl_engine = false
if all_engines or get_option('engines').contains('gl')
    gl_engine = true
    config_h.set10('THORVG_GL_ENGINE_SUPPORT', true)
endif

wg_engine = false
if all_engines or get_option('engines').contains('wg')
    wg_engine = true
    config_h.set10('THORVG_WG_ENGINE_SUPPORT', true)
endif

# Partial Rendering
if get_option('partial')
  config_h.set10('THORVG_PARTIAL_RENDER_SUPPORT', true)
endif

# Precision
if get_option('precision') == '64'
  config_h.set10('THORVG_64BIT_SUPPORT', true)
endif

# Loaders
all_loaders = get_option('loaders').contains('all')
svg_loader = all_loaders or get_option('loaders').contains('svg')
png_loader = all_loaders or get_option('loaders').contains('png')
jpg_loader = all_loaders or get_option('loaders').contains('jpg')
lottie_loader = all_loaders or get_option('loaders').contains('lottie')
ttf_loader = all_loaders or get_option('loaders').contains('ttf')
otf_loader = all_loaders or get_option('loaders').contains('otf')
webp_loader = all_loaders or get_option('loaders').contains('webp')
gif_loader = all_loaders or get_option('loaders').contains('gif')

# experimental in the development
media_loader = get_option('loaders').contains('media')

# Savers
all_savers = get_option('savers').contains('all')
gif_saver = all_savers or get_option('savers').contains('gif')
png_saver = all_savers or get_option('savers').contains('png')

# Logging
logging = get_option('log')

# Loaders/savers config
if svg_loader
    config_h.set10('THORVG_SVG_LOADER_SUPPORT', true)
endif

if png_loader
   config_h.set10('THORVG_PNG_LOADER_SUPPORT', true)
endif

if jpg_loader
    config_h.set10('THORVG_JPG_LOADER_SUPPORT', true)
endif

if gif_loader
    config_h.set10('THORVG_GIF_LOADER_SUPPORT', true)
endif

if lottie_loader
    config_h.set10('THORVG_LOTTIE_LOADER_SUPPORT', true)
endif

if ttf_loader
    config_h.set10('THORVG_SFNT_LOADER_SUPPORT', true)
    config_h.set10('THORVG_TTF_LOADER_SUPPORT', true)
endif

if otf_loader
    config_h.set10('THORVG_SFNT_LOADER_SUPPORT', true)
    config_h.set10('THORVG_OTF_LOADER_SUPPORT', true)
endif

if webp_loader
    config_h.set10('THORVG_WEBP_LOADER_SUPPORT', true)
endif

if media_loader
    config_h.set10('THORVG_MEDIA_LOADER_SUPPORT', true)
endif

if gif_saver
    config_h.set10('THORVG_GIF_SAVER_SUPPORT', true)
endif

if png_saver
    config_h.set10('THORVG_PNG_SAVER_SUPPORT', true)
endif

# Vectorization
simd_type = 'none'

# Bindings
if get_option('bindings').contains('capi')
    config_h.set10('THORVG_CAPI_BINDING_SUPPORT', true)
endif

# Log
if logging
    config_h.set10('THORVG_LOG_ENABLED', true)
endif

# File IO
if get_option('file') == true
    config_h.set10('THORVG_FILE_IO_SUPPORT', true)
endif

# Extra
lottie_exp = lottie_loader and (get_option('extra').contains('all') or get_option('extra').contains('lottie_exp'))

if lottie_exp
    config_h.set10('THORVG_LOTTIE_EXPRESSIONS_SUPPORT', true)
endif

openmp = get_option('extra').contains('all') or get_option('extra').contains('openmp')

if openmp
    config_h.set10('THORVG_OPENMP_SUPPORT', true)
endif

gl_variant = ''

if gl_engine
    if get_option('extra').contains('opengl_es')
        gl_variant = 'OpenGL ES'
    else
        gl_variant = 'OpenGL'
    endif
else
    gl_variant = 'None'
endif

# Miscellaneous
config_h.set10('WIN32_LEAN_AND_MEAN', true)

headers = [include_directories('inc'), include_directories('.')]

subdir('inc')
subdir('src')

configure_file(
    output: 'config.h',
    configuration: config_h
)

tests = get_option('tests')
if tests
    if import('fs').exists('test/meson.build')
        subdir('test')
    else
        warning('Unit tests are unavailable; skipping tests.')
        tests = false
    endif
endif

summary(
  {
    'Build Type': get_option('buildtype'),
    'Prefix': get_option('prefix'),
    'File I/O': get_option('file'),
    'Multi-Tasking': get_option('threads'),
    'Custom Allocator': get_option('allocator'),
    'Partial Rendering': get_option('partial'),
    'Precision': get_option('precision') + '-bit',
    'SIMD': simd_type,
    'Log Message': get_option('log'),
    'Tests': tests
  },
  bool_yn: true,
)

summary(
  {
    'CPU': cpu_engine,
    'GL': gl_engine,
    'WebGPU': wg_engine,
  },
  section: 'Render Backend',
  bool_yn: true,
)

summary(
  {
    'SVG': svg_loader,
    'TTF': ttf_loader,
    'OTF': otf_loader,
    'LOTTIE': lottie_loader,
    'PNG': png_loader,
    'JPG': jpg_loader,
    'WEBP': webp_loader,
    'GIF': gif_loader,
    'MEDIA': media_loader,
  },
  section: 'Loader',
  bool_yn: true,
)

summary(
  {
    'GIF': gif_saver,
    'PNG': png_saver,
  },
  section: 'Saver',
  bool_yn: true,
)

summary(
  {
    'CAPI': get_option('bindings').contains('capi'),
  },
  section: 'Binding',
  bool_yn: true,
)

summary(
  {
    'Lottie Expressions': lottie_exp,
    'OpenMP': openmp,
    'OpenGL Variant': gl_variant
  },
  section: 'Extra',
  bool_yn: true,
)
