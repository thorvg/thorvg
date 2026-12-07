if get_option('static')
    subdir('static/load')
else
    subdir('external')
    if not png_dep.found()
        subdir('static/load')
    endif
endif
