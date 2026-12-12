submodule_dep = []

subdir('raw')

if tvg_loader
    subdir('tvg')
endif

if svg_loader
    subdir('svg')
endif

if ttf_loader or otf_loader
    subdir('sfnt')
endif

if lottie_loader
    subdir('lottie')
endif

if png_loader or png_saver
    subdir('png')
endif

if jpg_loader
    subdir('jpg')
endif

if webp_loader
    subdir('webp')
endif

if media_loader
    subdir('media')
endif

if gif_loader or gif_saver
    subdir('gif')
endif

module_dep = declare_dependency(
    dependencies: submodule_dep,
    include_directories : include_directories('.'),
)
