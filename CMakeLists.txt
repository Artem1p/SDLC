cmake_minimum_required(VERSION 3.21)
project(FlowerBox VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2 Test)
qt_standard_project_setup(REQUIRES 6.5)

# Логика без интерфейса: её же собирают тесты (REQ-MAINT-001)
add_library(flowerbox_core STATIC
    src/core/Packaging.h
    src/core/Packaging.cpp
)
target_include_directories(flowerbox_core PUBLIC src)
target_link_libraries(flowerbox_core PUBLIC Qt6::Core)

qt_add_executable(FlowerBox
    src/main.cpp
    src/models/FlowerListModel.h
    src/models/FlowerListModel.cpp
    src/models/BouquetBuilder.h
    src/models/BouquetBuilder.cpp
)

# регистрация QML-типов подключает заголовки моделей по имени файла
target_include_directories(FlowerBox PRIVATE src src/models)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(FlowerBox
    URI FlowerBox
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/components/BottomCarousel.qml
        qml/components/Card.qml
        qml/components/Stepper.qml
        qml/components/SectionTitle.qml
        qml/pages/HomePage.qml
        qml/pages/CatalogPage.qml
        qml/pages/BuilderPage.qml
        qml/pages/CartPage.qml
        qml/pages/ProfilePage.qml
    RESOURCES
        resources/images/logo.png
        resources/icons/home.svg
        resources/icons/home_on.svg
        resources/icons/catalog.svg
        resources/icons/catalog_on.svg
        resources/icons/builder.svg
        resources/icons/builder_on.svg
        resources/icons/cart.svg
        resources/icons/cart_on.svg
        resources/icons/profile.svg
        resources/icons/profile_on.svg
)

target_link_libraries(FlowerBox PRIVATE flowerbox_core Qt6::Quick Qt6::QuickControls2)

set_target_properties(FlowerBox PROPERTIES
    WIN32_EXECUTABLE TRUE
    QT_ANDROID_PACKAGE_NAME "by.bsuir.flowerbox"
    QT_ANDROID_APP_NAME "FlowerBox"
)

# ---------- тесты ----------
enable_testing()
qt_add_executable(tst_packaging tests/tst_packaging.cpp)
target_link_libraries(tst_packaging PRIVATE flowerbox_core Qt6::Test)
add_test(NAME tst_packaging COMMAND tst_packaging)
