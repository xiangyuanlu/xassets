set(TARGETNAME resource)

include(CMakeRC.cmake)

if(${RAINBOW_C} STREQUAL on)
cmrc_add_resource_library(
  resource_yaml
  NAMESPACE
  yaml
  WHENCE
  rainbowC_yaml
  PREFIX
  yaml
  "rainbowC_yaml/global.yaml"
  "rainbowC_yaml/port.yaml"
  "rainbowC_yaml/strip.yaml"
  "rainbowC_yaml/user.yaml"
  "rainbowC_yaml/gpio.yaml"
  "rainbowC_yaml/whitelist.yaml"
  "rainbowC_yaml/timezone.yaml"
  "rainbowC_yaml/ntp.yaml"
  "rainbowC_yaml/north.yaml"
  "rainbowC_yaml/zigbee.yaml"
  "rainbowC_yaml/zigbeenode.yaml"
  "rainbowC_yaml/ccb_iot.yaml"
  "rainbowC_yaml/metricid.yaml"
  )
  cmrc_add_resource_library(
    resource_misc
    NAMESPACE
    misc
    WHENCE
    misc
    PREFIX
    misc
    # "misc/S68xassets"
    # "misc/S30bond"
    # "misc/S05watchdog.sh"
    # "misc/interfaces_bond"
    # "misc/interfaces_normal"
    )
else()
cmrc_add_resource_library(
  resource_yaml
  NAMESPACE
  yaml
  WHENCE
  yaml
  PREFIX
  yaml
  "yaml/global.yaml"
  "yaml/port.yaml"
  "yaml/strip.yaml"
  "yaml/user.yaml"
  "yaml/gpio.yaml"
  "yaml/whitelist.yaml"
  "yaml/timezone.yaml"
  "yaml/ntp.yaml"
  "yaml/north.yaml"
  "yaml/zigbee.yaml"
  "yaml/zigbeenode.yaml"
  "yaml/gpio_a3000.yaml"
  "yaml/ccb_iot.yaml"
  "yaml/metricid.yaml"
  "yaml/global_c02pro.yaml"
  )

  cmrc_add_resource_library(
    resource_misc
    NAMESPACE
    misc
    WHENCE
    misc
    PREFIX
    misc
    "misc/S68xassets"
    "misc/S30bond"
    "misc/S05watchdog.sh"
    "misc/interfaces_bond"
    "misc/interfaces_normal"
    )
 endif()



  
