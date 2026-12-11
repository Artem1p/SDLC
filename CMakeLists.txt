cmake_minimum_required(VERSION 3.21)
project(FlowerBox VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2 Network Test)
qt_standard_project_setup(REQUIRES 6.5)

# Логика без интерфейса: её же собирают тесты (REQ-MAINT-001)
add_library(flowerbox_core STATIC
    src/core/Packaging.h
    src/core/Packaging.cpp
    src/core/Pricing.h
    src/core/Pricing.cpp
    src/core/BouquetLayout.h
    src/core/BouquetLayout.cpp
    src/core/Catalog.h
    src/core/Catalog.cpp
    src/core/Flowers.h
    src/core/Flowers.cpp
    src/core/Validation.h
    src/core/Validation.cpp
    src/core/Delivery.h
    src/core/Delivery.cpp
)
target_include_directories(flowerbox_core PUBLIC src)
target_link_libraries(flowerbox_core PUBLIC Qt6::Core)

qt_add_executable(FlowerBox
    src/main.cpp
    src/models/FlowerListModel.h
    src/models/FlowerListModel.cpp
    src/models/BouquetPhoto.h
    src/models/BouquetPhoto.cpp
    src/models/BouquetBuilder.h
    src/models/BouquetBuilder.cpp
    src/models/ProductListModel.h
    src/models/ProductListModel.cpp
    src/models/CartModel.h
    src/models/CartModel.cpp
    src/models/Shop.h
    src/models/Shop.cpp
    src/net/ApiClient.h
    src/net/ApiClient.cpp
    src/models/Validator.h
)

# регистрация QML-типов подключает заголовки моделей по имени файла
target_include_directories(FlowerBox PRIVATE src src/models src/net)

set_source_files_properties(qml/Theme.qml qml/Nav.qml qml/UserData.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# картинки букетов: цветы, слои упаковки во всех цветах, готовые букеты каталога
# картинки упаковки; фото цветов загружает флорист в панели сервера
file(GLOB FB_PICTURES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS
    resources/pack/*.png
    resources/pack/photos/*.jpg
    resources/flowers/roseRed.png
    resources/flowers/euca.png)

qt_add_qml_module(FlowerBox
    URI FlowerBox
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/Nav.qml
        qml/UserData.qml
        qml/components/BottomCarousel.qml
        qml/components/Card.qml
        qml/components/Stepper.qml
        qml/components/SectionTitle.qml
        qml/components/BouquetPreview.qml
        qml/components/BouquetMosaic.qml
        qml/components/RoundedPhoto.qml
        qml/components/SplashScreen.qml
        qml/components/ProductCard.qml
        qml/components/Chip.qml
        qml/components/PrimaryButton.qml
        qml/components/Sheet.qml
        qml/components/CheckoutSheet.qml
        qml/components/SubPage.qml
        qml/components/Toggle.qml
        qml/components/Field.qml
        qml/pages/HomePage.qml
        qml/pages/CatalogPage.qml
        qml/pages/BuilderPage.qml
        qml/pages/CartPage.qml
        qml/pages/ProfilePage.qml
        qml/pages/ProductPage.qml
        qml/pages/ReviewsPage.qml
        qml/pages/TrackingPage.qml
        qml/pages/NotificationsPage.qml
        qml/pages/FavoritesPage.qml
        qml/pages/OccasionPage.qml
        qml/pages/AddressesPage.qml
        qml/pages/PaymentsPage.qml
        qml/pages/NotifySettingsPage.qml
        qml/pages/SupportPage.qml
        qml/pages/IntroPage.qml
        qml/pages/LoginPage.qml
        qml/pages/ProfileEditPage.qml
        qml/pages/ServerPage.qml
        qml/pages/AboutPage.qml
        qml/pages/PolicyPage.qml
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
        resources/icons/heart.svg
        resources/icons/heart_on.svg
        resources/icons/filter.svg
        resources/icons/search.svg
        resources/icons/trash.svg
        resources/icons/edit.svg
        resources/icons/bell.svg
        ${FB_PICTURES}
)

target_link_libraries(FlowerBox PRIVATE flowerbox_core Qt6::Quick Qt6::QuickControls2 Qt6::Network)

set_target_properties(FlowerBox PROPERTIES
    WIN32_EXECUTABLE TRUE
    QT_ANDROID_PACKAGE_NAME "by.bsuir.flowerbox"
    QT_ANDROID_APP_NAME "FlowerBox"
    # свой манифест: иконка и http к серверу в локальной сети
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

# ---------- сервер магазина и панель флориста (только для ПК) ----------
if(NOT ANDROID)
    qt_add_executable(FlowerBoxServer
        src/server/main.cpp
        src/server/HttpServer.h
        src/server/HttpServer.cpp
        src/server/TelegramBot.h
        src/server/TelegramBot.cpp
        src/server/ShopServer.h
        src/server/ShopServer.cpp
        src/server/FlowerImage.h
        src/server/FlowerImage.cpp
        src/models/Validator.h
    )
    target_include_directories(FlowerBoxServer PRIVATE src src/server src/models)
    # панель рисует букеты тем же компонентом, что и приложение (копия файла в модуль сервера)
    configure_file(qml/components/BouquetPreview.qml ${CMAKE_CURRENT_BINARY_DIR}/server_qml/BouquetPreview.qml COPYONLY)
    set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/server_qml/BouquetPreview.qml PROPERTIES QT_RESOURCE_ALIAS BouquetPreview.qml)
    qt_add_qml_module(FlowerBoxServer
        URI FlowerBoxServer
        VERSION 1.0
        QML_FILES qml/server/Panel.qml ${CMAKE_CURRENT_BINARY_DIR}/server_qml/BouquetPreview.qml
        RESOURCES ${FB_PICTURES}
    )
    # сайт магазина встроен в сервер и открывается по его адресу: http://<адрес>:8080/
    file(GLOB FB_WEB RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS web/*.html web/*.css web/*.js web/*.svg)
    qt_add_resources(FlowerBoxServer "web" PREFIX "/web" BASE "web" FILES ${FB_WEB})
    target_link_libraries(FlowerBoxServer PRIVATE flowerbox_core Qt6::Quick Qt6::QuickControls2 Qt6::Network)
    set_target_properties(FlowerBoxServer PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# ---------- тесты ----------
# запускаются на ПК; в APK тестовый exe не нужен
if(NOT ANDROID)
    enable_testing()
    qt_add_executable(tst_packaging tests/tst_packaging.cpp)
    target_link_libraries(tst_packaging PRIVATE flowerbox_core Qt6::Test)
    add_test(NAME tst_packaging COMMAND tst_packaging)
    qt_add_executable(tst_shop tests/tst_shop.cpp)
    target_link_libraries(tst_shop PRIVATE flowerbox_core Qt6::Test)
    add_test(NAME tst_shop COMMAND tst_shop)

    # сквозной тест: модели приложения + настоящий сервер на localhost
    qt_add_executable(tst_network tests/tst_network.cpp
        src/models/FlowerListModel.cpp src/models/BouquetPhoto.cpp src/models/BouquetBuilder.cpp src/models/ProductListModel.cpp
        src/models/CartModel.cpp src/models/Shop.cpp src/net/ApiClient.cpp
        src/server/HttpServer.cpp src/server/TelegramBot.cpp src/server/ShopServer.cpp src/server/FlowerImage.cpp)
    qt_add_resources(tst_network "tst_pack_res" PREFIX "/qt/qml/FlowerBox" BASE "." FILES ${FB_PICTURES})
    target_include_directories(tst_network PRIVATE src)
    target_link_libraries(tst_network PRIVATE flowerbox_core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Test)
    add_test(NAME tst_network COMMAND tst_network)
endif()
