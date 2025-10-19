idf_component_register(
    # SRCS表示要包含的`.c`文件
    SRCS
        "main.c"
        "dri/KEYBOARD_Driver.c"
        "dri/MOTOR_Driver.c"
        "dri/AUDIO_Driver.c"
        "dri/LED_Driver.c"
        "dri/FINGER_Driver.c"
        "dri/BT_Driver.c"
        "dri/WIFI_Driver.c"
        "dri/SNTP_Driver.c"
        "dri/PASSWORD_Driver.c"
        "dri/OTA_Driver.c"
    # INCLUDE_DIRS表示要包含的`.h`文件的目录
    INCLUDE_DIRS
        "./dri"
)