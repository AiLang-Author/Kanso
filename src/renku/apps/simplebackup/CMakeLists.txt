# BackupQueue.cpp is a second program. SBWindow launches it by signature.
renku_port_program(SimpleBackup
    RDEFS SimpleBackup.rdef
    EXCLUDE BackupQueue.cpp
)
target_include_directories(renku_port_SimpleBackup PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/BackupQueue)
if(TARGET SimpleBackup)
    target_include_directories(SimpleBackup PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/BackupQueue)
endif()

renku_port_program(SimpleBackupQueue
    OUTPUT_NAME SimpleBackupQueue
    RDEFS BackupQueue/SBQueue.rdef
    EXCLUDE
        BarberPole.cpp
        SBApp.cpp
        SBControls.cpp
        SBDateControl.cpp
        SBListItem.cpp
        SBSettings.cpp
        SBWindow.cpp
        SWDOpenFilePanel.cpp
        SettingsFilePanel.cpp
        utilities.cpp
)
