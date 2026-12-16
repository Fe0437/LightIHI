# Each example is guarded by the target it actually needs. Only selected_source requires a platform
# backend, so a platform without one still builds and runs the rest.

lightihi_add_program(lightihi_validate_sample validate_sample)
target_link_libraries(lightihi_validate_sample PRIVATE LightIHI::LightIHI)
lightihi_configure_target(lightihi_validate_sample)

if(TARGET LightIHI::FakeBackend)
  lightihi_add_program(lightihi_scripted_input scripted_input)
  target_link_libraries(lightihi_scripted_input PRIVATE LightIHI::FakeBackend)
  lightihi_configure_target(lightihi_scripted_input)
endif()

if(TARGET LightIHI::Backend)
  lightihi_add_program(lightihi_selected_source selected_source)
  target_link_libraries(lightihi_selected_source PRIVATE LightIHI::Backend)
  lightihi_configure_target(lightihi_selected_source)
endif()
