//****************************************************************************************
//	MIT License
//****************************************************************************************
//	Copyright (c) 2012-2020 University of Bremen, Germany.
//	Copyright (c) 2015-2020 DFKI GmbH Bremen, Germany.
//	Copyright (c) 2020 Johannes Kepler University Linz, Austria.
//****************************************************************************************

#include "../crave/RandomSeedManager.hpp"

#include <systemc>

namespace {
const char* crave_current_systemc_process_name() {
  auto process = sc_core::sc_get_current_process_handle();
  return process.valid() ? process.name() : nullptr;
}

struct CraveSystemCProcessNameRegistrar {
  CraveSystemCProcessNameRegistrar() {
    RandomSeedManager::set_process_name_provider(&crave_current_systemc_process_name);
  }
};

CraveSystemCProcessNameRegistrar g_crave_systemc_process_name_registrar;
}  // namespace

extern "C" void crave_systemc_link_anchor() {}
