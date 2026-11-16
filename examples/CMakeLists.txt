# Each example is guarded by the target it actually needs. Only selected_source requires a platform
# backend, so a platform without one still builds and runs the rest.

lightphi_add_program(lightphi_validate_sample validate_sample)
target_link_libraries(lightphi_validate_sample PRIVATE LightPHI::LightPHI)
lightphi_configure_target(lightphi_validate_sample)

if(TARGET LightPHI::FakeBackend)
  lightphi_add_program(lightphi_scripted_input scripted_input)
  target_link_libraries(lightphi_scripted_input PRIVATE LightPHI::FakeBackend)
  lightphi_configure_target(lightphi_scripted_input)
endif()

if(TARGET LightPHI::Backend)
  lightphi_add_program(lightphi_selected_source selected_source)
  target_link_libraries(lightphi_selected_source PRIVATE LightPHI::Backend)
  lightphi_configure_target(lightphi_selected_source)
endif()
