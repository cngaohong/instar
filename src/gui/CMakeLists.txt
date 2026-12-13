qt_add_executable(jyotish-gui
    main.cpp
    MainWindow.cpp
    MainWindow.h
    BirthDataDialog.cpp
    BirthDataDialog.h
    ChartWidget.cpp
    ChartWidget.h
    DashaTimelineWidget.cpp
    DashaTimelineWidget.h
    I18n.cpp
    I18n.h
    Theme.cpp
    Theme.h
    # Windows 资源文件：把北极星图标嵌进 PE，资源管理器/任务栏显示的就是它。
    app.rc
    # Qt 资源：窗口图标从 :/app.ico 读取，不依赖外部文件。
    resources.qrc)

target_link_libraries(jyotish-gui PRIVATE Qt6::Widgets Qt6::PrintSupport jyotish_core)
# 主程序品牌名：instar（中文名「印星」），内部 CMake 目标名保留以兼容构建脚本。
set_target_properties(jyotish-gui PROPERTIES WIN32_EXECUTABLE TRUE OUTPUT_NAME "instar")
# windres 不会自己跟踪 .rc 里引用的 .ico：显式声明依赖，
# 否则换了图标重新构建只会重新链接，PE 里还是旧图标。
set_source_files_properties(app.rc PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/app.ico")

# windres 需要能按 "app.ico" 找到图标（.rc 里的路径是相对的）。
target_include_directories(jyotish-gui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# 随 GUI 一起分发地名库与时区表（独立目标，数据文件更新后一定会重新拷贝）。
jyotish_copy_data(jyotish-gui)

# 随 GUI 一起分发高精度星历数据。
file(GLOB JYOTISH_GUI_EPHE_FILES "${CMAKE_SOURCE_DIR}/ephe/*.se1")
add_custom_command(TARGET jyotish-gui POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:jyotish-gui>/ephe")
foreach(ephe_file IN LISTS JYOTISH_GUI_EPHE_FILES)
    get_filename_component(ephe_name "${ephe_file}" NAME)
    add_custom_command(TARGET jyotish-gui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${ephe_file}" "$<TARGET_FILE_DIR:jyotish-gui>/ephe/${ephe_name}")
endforeach()

# 一键部署：把可运行的分发包（exe + Qt 运行库 + 插件 + 地名库 + 星历）
# 复制到工作区顶层，编译完执行 --target deploy 即可，不必手工找文件。
add_custom_target(deploy
    COMMAND ${CMAKE_COMMAND} -E echo "部署到工作区顶层…"
    COMMAND python "${CMAKE_SOURCE_DIR}/tools/deploy.py"
    DEPENDS jyotish-gui
    COMMENT "Deploying Jyotish Studio to the workspace root"
    VERBATIM)

# 星盘控件测试：吉凶归类、相位宫位、点击选中。
add_executable(chart_widget_smoke
    ${CMAKE_SOURCE_DIR}/tests/chart_widget_smoke.cpp
    ChartWidget.cpp
    ChartWidget.h
    I18n.cpp
    Theme.cpp)
target_link_libraries(chart_widget_smoke PRIVATE Qt6::Widgets jyotish_core)
target_include_directories(chart_widget_smoke PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME chart_widget_smoke COMMAND chart_widget_smoke)

# 出生资料对话框的冒烟测试（只构造不显示，不需要额外依赖）。
add_executable(dialog_smoke
    ${CMAKE_SOURCE_DIR}/tests/dialog_smoke.cpp
    BirthDataDialog.cpp
    BirthDataDialog.h
    I18n.cpp
    Theme.cpp)
target_link_libraries(dialog_smoke PRIVATE Qt6::Widgets jyotish_core)
target_include_directories(dialog_smoke PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
jyotish_copy_data(dialog_smoke)
add_test(NAME dialog_smoke COMMAND dialog_smoke)

# 星历页的界面冒烟测试：日期能否任意输入、会不会被拉回出生日。
add_executable(ephemeris_ui_smoke
    ${CMAKE_SOURCE_DIR}/tests/ephemeris_ui_smoke.cpp
    MainWindow.cpp
    MainWindow.h
    BirthDataDialog.cpp
    BirthDataDialog.h
    ChartWidget.cpp
    ChartWidget.h
    DashaTimelineWidget.cpp
    DashaTimelineWidget.h
    I18n.cpp
    Theme.cpp)
target_link_libraries(ephemeris_ui_smoke PRIVATE Qt6::Widgets Qt6::PrintSupport jyotish_core)
target_include_directories(ephemeris_ui_smoke PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
jyotish_copy_data(ephemeris_ui_smoke)
add_custom_command(TARGET ephemeris_ui_smoke POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:ephemeris_ui_smoke>/ephe"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/ephe"
            "$<TARGET_FILE_DIR:ephemeris_ui_smoke>/ephe")
add_test(NAME ephemeris_ui_smoke COMMAND ephemeris_ui_smoke)

# 流年页「当前」实时跟随的冒烟测试：时刻每秒走动、表格复用、取消即冻结。
add_executable(annual_live_smoke
    ${CMAKE_SOURCE_DIR}/tests/annual_live_smoke.cpp
    MainWindow.cpp
    MainWindow.h
    BirthDataDialog.cpp
    BirthDataDialog.h
    ChartWidget.cpp
    ChartWidget.h
    DashaTimelineWidget.cpp
    DashaTimelineWidget.h
    I18n.cpp
    Theme.cpp)
target_link_libraries(annual_live_smoke PRIVATE Qt6::Widgets Qt6::PrintSupport jyotish_core)
target_include_directories(annual_live_smoke PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
jyotish_copy_data(annual_live_smoke)
add_custom_command(TARGET annual_live_smoke POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:annual_live_smoke>/ephe"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/ephe"
            "$<TARGET_FILE_DIR:annual_live_smoke>/ephe")
add_test(NAME annual_live_smoke COMMAND annual_live_smoke)
