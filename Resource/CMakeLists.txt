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
  "yaml/global.yaml")

  
