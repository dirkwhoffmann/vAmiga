target_include_directories(VACore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(VACore PRIVATE

Motherboard.cpp

)

add_subdirectory(Akiko)
add_subdirectory(ATA)
add_subdirectory(BatteryRam)
add_subdirectory(Cdtv)
add_subdirectory(FatGary)
add_subdirectory(Gayle)
add_subdirectory(IDEController)
add_subdirectory(Ramsey)
add_subdirectory(SCSI)
add_subdirectory(SuperDMAC)
