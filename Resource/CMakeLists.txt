set(TARGETNAME resource)

include(CMakeRC.cmake)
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

  
