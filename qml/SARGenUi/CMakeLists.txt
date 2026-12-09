set_source_files_properties(Theme.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

qt_add_library(sargen_ui STATIC)

qt_add_qml_module(sargen_ui
    URI SARGenUi
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    QML_FILES
        BeaconPage.qml
        Card.qml
        CodewordView.qml
        EpirbPage.qml
        ExportButton.qml
        FieldLabel.qml
        FrameFieldsView.qml
        FrequencyField.qml
        LogPage.qml
        Main.qml
        MenuButton.qml
        NavButton.qml
        NavRail.qml
        NumberField.qml
        OnAirIndicator.qml
        PageHeader.qml
        PocsagPage.qml
        ResponsivePage.qml
        SettingsPage.qml
        StatusFooter.qml
        Theme.qml
        TopBar.qml
        TxPanel.qml
)
