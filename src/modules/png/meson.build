if png_loader
    if get_option('static')
        subdir('static/load')
    else
        subdir('external')
        if not png_dep.found()
            subdir('static/load')
        endif
    endif
endif

if png_saver
    subdir('static/save')
endif
