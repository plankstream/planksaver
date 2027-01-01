qt_add_executable(planksaver
    main.cpp
    appupdate.cpp
    appupdate.h
    translations.cpp
    translations.h
    config.cpp
    config.h
    idle.cpp
    idle.h
    mediaserver.cpp
    mediaserver.h
    net.cpp
    net.h
    overlay.cpp
    overlay.h
    pictures.cpp
    pictures.h
    weather.cpp
    weather.h
)

ecm_add_qml_module(planksaver
    URI io.github.plankstream.planksaver
    GENERATE_PLUGIN_SOURCE
    NO_IMPORT_SCAN
    DEPENDENCIES
        QtQuick
        org.kde.bigscreen.ui
        org.kde.kirigami
)

ecm_target_qml_sources(planksaver SOURCES
    qml/Clock.qml
    qml/Fireplace.qml
    qml/FolderShow.qml
    qml/Main.qml
    qml/Saver.qml
    qml/SettingsPage.qml
    qml/Waves.qml
)

# Picture of the Day comes from Plasma's own wallpaper, when it's installed (kdeplasma6-addons), so this
# part is loaded only when it's chosen and isn't compiled with the rest
qt_add_resources(planksaver "potd"
    PREFIX "/"
    FILES potd/PictureOfTheDay.qml
)

# The fireplace: its pictures, and the flames, drawn by the graphics chip
qt_add_resources(planksaver "fireplace"
    PREFIX "/"
    FILES
        fireplace/bricks.svg
        fireplace/light.svg
        fireplace/logs.svg
        fireplace/logs-glow.svg
        fireplace/coals.svg
        fireplace/coals-glow.svg
)
qt_add_shaders(planksaver "fireplace-shaders"
    PREFIX "/"
    FILES fireplace/fire.frag
)

# Waves: the dots, drawn by the graphics chip
qt_add_shaders(planksaver "waves-shaders"
    PREFIX "/"
    FILES waves/waves.frag
)

qt_add_resources(planksaver "icon"
    PREFIX "/"
    BASE ".."
    FILES ../io.github.plankstream.PlankSaver.svg
)

target_compile_definitions(planksaver PRIVATE
    PROJECT_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(planksaver PRIVATE
    Qt::Core
    Qt::DBus
    Qt::Gui
    Qt::Network
    Qt::Qml
    Qt::Quick
    Qt::QuickControls2
    KF6::CoreAddons
    KF6::I18n
    KF6::I18nQml
    KF6::IdleTime
    LayerShellQt::Interface
)

install(TARGETS planksaver ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
