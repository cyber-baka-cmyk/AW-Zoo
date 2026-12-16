cmake_minimum_required(VERSION 3.24)
project(perimeter-operator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent Sql)

set(PROJECT_SOURCES

    # Application
    src/app/main.cpp

    # UI
    src/ui/mainwindow.cpp
    src/ui/dbviewerwindow.cpp
    src/ui/journal_window.cpp
    src/ui/logindialog.cpp
    src/ui/settingsdialog.cpp

    # Database
    src/database/dbmanager.cpp
    src/database/dbjournalwriter.cpp

    # Journal
    src/journal/filejournalwriter.cpp

    # Models
    src/models/operator_view_model.cpp
)

# ============================================================
# Header Files
# Headers are listed explicitly for Qt AUTOMOC
# ============================================================

set(PROJECT_HEADERS

    # Alerts
    include/alerts/alert.h
    include/alerts/alertkind.h
    include/alerts/alertlog.h
    include/alerts/alertstatus.h
    include/alerts/ialertsource.h

    # Sources
    include/sources/camerasource.h
    include/sources/manualsource.h

    # Database
    include/database/dbmanager.h
    include/database/dbjournalwriter.h

    # Journal
    include/journal/ijournalwriter.h
    include/journal/journalentry.h
    include/journal/filejournalwriter.h

    # Models
    include/models/animal.h
    include/models/operator.h
    include/models/operator_view_model.h
    include/models/role.h
    include/models/shift.h
    include/models/user.h
    include/models/zone.h

    # UI
    include/ui/mainwindow.h
    include/ui/dbviewerwindow.h
    include/ui/journal_window.h
    include/ui/logindialog.h
    include/ui/settingsdialog.h
)

add_executable(perimeter-operator
    ${PROJECT_SOURCES}
    ${PROJECT_HEADERS}
)

target_include_directories(perimeter-operator
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(perimeter-operator PRIVATE Qt6::Widgets Qt6::Concurrent Qt6::Sql)
target_include_directories(perimeter-operator PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})