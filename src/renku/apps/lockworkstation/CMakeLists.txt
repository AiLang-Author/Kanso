# The preflet is a second program. Both makefiles name the binary
# LockWorkstation, so the preflet keeps its own output name.
renku_port_program(LockWorkstation
    RDEFS application/resources.rdef
    EXCLUDE preflet/mApp.cpp preflet/mBitmap.cpp preflet/mWindow.cpp
)
renku_port_program(LockWorkstationPreflet
    OUTPUT_NAME LockWorkstationPreflet
    RDEFS preflet/resources.rdef
    EXCLUDE application/mApp.cpp application/mBitmap.cpp application/mWindow.cpp
        application/mClockView.cpp
)
