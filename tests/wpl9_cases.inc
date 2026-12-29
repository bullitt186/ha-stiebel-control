// Included by test_can_logic.cpp after the firmware and test helpers.
TEST_CASE("model routes preserve defaults and WPL17 ownership", "[routes]") {
    for (const ModelProfile* model : {&kProfileGeneric, &kProfileWpl13e, &kProfileWpl18e, &kProfileTtl33}) {
        for (uint16_t index : {0x0013, 0x0a06, 0x010e}) {
            auto r = resolveSignalRoute(*model, index, cm_manager);
            CHECK(r.writeMember == cm_manager);
            CHECK(r.readMember == cm_manager);
            CHECK(r.stateMember == cm_manager);
        }
    }
    for (uint16_t index : {0x0013, 0x0a06, 0x010e}) {
        auto r = resolveSignalRoute(kProfileWpl17, index, cm_manager);
        CHECK(r.writeMember == cm_kessel_canb);
        CHECK(r.readMember == cm_kessel_canb);
        CHECK(r.stateMember == cm_kessel_canb);
    }
    auto room = resolveSignalRoute(kProfileWpl9, 0x0005, cm_manager);
    CHECK(room.writeMember == cm_manager);
    CHECK(room.readMember == cm_manager);
}

TEST_CASE("WPL9 DHW writes and feedback use the MANAGER", "[routes]") {
    // Bus scan of 2026-12-06: the MANAGER (0x480) answers EINSTELL_SPEICHERSOLLTEMP 0x0013 = 50.0
    // and EINSTELL_SPEICHERSOLLTEMP2 0x0a06 = 47.5; writes on KESSEL_CANB did not change the WPM.
    CHECK_FALSE(kProfileWpl9.canBDhwRoutes);
    for (uint16_t index : {0x0013, 0x0a06}) {
        auto r = resolveSignalRoute(kProfileWpl9, index, cm_manager);
        CHECK(r.writeMember == cm_manager);
        CHECK(r.readMember == cm_manager);
        CHECK(r.stateMember == cm_manager);
    }
}

TEST_CASE("configured DHW commands send short and extended register frames", "[routes][can]") {
    const bool wpl17 = std::strcmp(HA_DEVICE_MODEL_STR, "wpl17") == 0;
    const bool wpla7 = std::strcmp(HA_DEVICE_MODEL_STR, "wpla7") == 0;
    const uint8_t writeFirst = (wpl17 || wpla7) ? 0x40 : 0x90;
    const uint8_t writeSecond = (wpl17 || wpla7) ? 0x01 : 0x00;
    fake_can().sent.clear();
    writeConfiguredSignal(cm_manager, "EINSTELL_SPEICHERSOLLTEMP", "49");
    REQUIRE(fake_can().sent.size() == 2);
    CHECK(fake_can().sent[0] == std::vector<uint8_t>{writeFirst, writeSecond, 0x13, 0x01, 0xea, 0, 0});
    CHECK(fake_can().sent[1] == std::vector<uint8_t>{static_cast<uint8_t>(writeFirst + 1), writeSecond, 0x13, 0, 0, 0, 0});
    fake_can().sent.clear();
    writeConfiguredSignal(cm_manager, "EINSTELL_SPEICHERSOLLTEMP2", "49");
    REQUIRE(fake_can().sent.size() == 2);
    CHECK(fake_can().sent[0] == std::vector<uint8_t>{writeFirst, writeSecond, 0xfa, 0x0a, 0x06, 0x01, 0xea});
    const uint8_t readFirst = static_cast<uint8_t>(writeFirst + 1);
    const uint8_t readSecond = writeSecond;
    CHECK(fake_can().sent[1] == std::vector<uint8_t>{readFirst, readSecond, 0xfa, 0x0a, 0x06, 0, 0});
}

TEST_CASE("WPL9 discovery uses the MANAGER command and state topics", "[routes][mqtt]") {
    if (std::strcmp(HA_DEVICE_MODEL_STR, "wpl9") != 0) return;
    for (size_t i : {0U, 1U}) {
        resetDiscoveryState();
        publishWritableNumberDiscovery(writableNumbers[i], true);
        std::string payload = mqttFindPayload("homeassistant/number/heatingpump/");
        const std::string base = std::string("heatingpump/MANAGER/") + writableNumbers[i].signalName;
        CHECK(payload.find("\"command_topic\":\"" + base + "/set\"") != std::string::npos);
        CHECK(payload.find("\"state_topic\":\"" + base + "/state\"") != std::string::npos);
    }
}

TEST_CASE("WPL9 SG Ready adapter shares DHW destinations and keeps room writes", "[routes][can]") {
    if (std::strcmp(HA_DEVICE_MODEL_STR, "wpl9") != 0) return;
    EspHomeSgReadyIO adapter;
    pendingReadbackCount = 0;
    pacedWriteCount = 0;
    pacedSentBefore = false;
    fake_millis() = 1000;
    fake_can().sent.clear();
    adapter.writeCanSignal("EINSTELL_SPEICHERSOLLTEMP", "49");
    CHECK(fake_can().sent.empty());       // queued (#85)
    pacedWriteStep();
    REQUIRE(fake_can().sent.size() == 1);
    REQUIRE(pendingReadbackCount == 1);  // settled read-back on the same member
    fake_millis() += READBACK_SETTLE_MS;
    pendingReadbackStep();
    REQUIRE(fake_can().sent.size() == 2);
    CHECK(fake_can().sent[0] == std::vector<uint8_t>{0x90, 0x00, 0x13, 1, 0xea, 0, 0});
    CHECK(fake_can().sent[1] == std::vector<uint8_t>{0x91, 0x00, 0x13, 0, 0, 0, 0});
    pacedWriteCount = 0;
    pendingReadbackCount = 0;
    fake_can().sent.clear();
    adapter.writeCanSignal("RAUMSOLLTEMP_I", "20");
    fake_millis() += PACED_WRITE_GAP_MS;
    pacedWriteStep();
    REQUIRE(fake_can().sent.size() == 1);
    fake_millis() += READBACK_SETTLE_MS;
    pendingReadbackStep();
    REQUIRE(fake_can().sent.size() == 2);
    CHECK(fake_can().sent[0][0] == 0x90);
    CHECK(fake_can().sent[1][0] == 0x91);
    pacedWriteCount = 0;
    pacedSentBefore = false;
    pendingReadbackCount = 0;
    fake_millis() = 0;
}

TEST_CASE("WPL9 heating curve is written on MISCHERMODUL_2 and read on the MANAGER", "[routes][mqtt][can]") {
    // Raw write test on a WPL 09 ACS classic (2026-12-29): the MANAGER (0x480) ignored a write of
    // 0x010e, MISCHERMODUL_2 (0x601) took 0x0021 and the MANAGER then answered 0x0021 too.
    const auto route = resolveSignalRoute(kProfileWpl9, 0x010e, cm_kessel_canb);
    CHECK(route.writeMember == cm_mischermodul_2);
    CHECK(route.readMember == cm_manager);
    CHECK(route.stateMember == cm_manager);
    CHECK(resolveSignalRoute(kProfileGeneric, 0x010e, cm_kessel_canb).writeMember == cm_kessel_canb);
    CHECK(kProfileWpl9.heatingCurveWritable());
    CHECK_FALSE(kProfileGeneric.heatingCurveWritable());
    CHECK_FALSE(kProfileWpl18e.heatingCurveWritable());
    if (std::strcmp(HA_DEVICE_MODEL_STR, "wpl9") != 0) {
        for (const auto& n : writableNumbers)  // other models keep the table step
            if (std::strcmp(n.signalName, "HEIZKURVE") == 0) CHECK(writableNumberStep(n) == n.step);
    }
    if (std::strcmp(HA_DEVICE_MODEL_STR, "wpl9") != 0) return;
    size_t hk1 = WRITABLE_NUMBER_COUNT;
    for (size_t i = 0; i < WRITABLE_NUMBER_COUNT; i++)
        if (std::strcmp(writableNumbers[i].signalName, "HEIZKURVE") == 0 && writableNumbers[i].member != cm_mischermodul_3) hk1 = i;
    REQUIRE(hk1 < WRITABLE_NUMBER_COUNT);
    CHECK(getWritableNumberMember(writableNumbers[hk1]) == &CanMembers[cm_manager]);

    resetDiscoveryState();
    publishWritableNumberDiscovery(writableNumbers[hk1], true);
    const std::string payload = mqttFindPayload("homeassistant/number/heatingpump/");
    CHECK(payload.find("\"command_topic\":\"heatingpump/MANAGER/HEIZKURVE/set\"") != std::string::npos);
    CHECK(payload.find("\"state_topic\":\"heatingpump/MANAGER/HEIZKURVE/state\"") != std::string::npos);
    // The WPM3 display sets the curve in 0.01 steps (owner, 2026-12-29).
    CHECK(payload.find("\"step\":0.01,") != std::string::npos);

    // et_cent_val: 0.35 is raw 35 (0x0023); 0x010e needs the extended index frame (0xfa).
    fake_can().sent.clear();
    CHECK(handleSetCommand("heatingpump/MANAGER/HEIZKURVE/set", "0.35"));
    REQUIRE(fake_can().sent.size() == 2);  // write + read-back request
    CHECK(fake_can().sent[0] == std::vector<uint8_t>{0xc0, 0x01, 0xfa, 0x01, 0x0e, 0x00, 0x23});
    CHECK(fake_can().sent[1] == std::vector<uint8_t>{0x91, 0x00, 0xfa, 0x01, 0x0e, 0x00, 0x00});
    // Both members are read again once settled, so HA gets the new MANAGER value.
    fake_can().sent.clear();
    fake_millis() += READBACK_SETTLE_MS;
    pendingReadbackStep();
    pendingReadbackStep();
    REQUIRE(fake_can().sent.size() == 2);
    CHECK(fake_can().sent[0] == std::vector<uint8_t>{0xc1, 0x01, 0xfa, 0x01, 0x0e, 0x00, 0x00});
    CHECK(fake_can().sent[1] == std::vector<uint8_t>{0x91, 0x00, 0xfa, 0x01, 0x0e, 0x00, 0x00});
    resetDiscoveryState();
}

TEST_CASE("WPL9 DHW setpoints accept half degrees", "[routes][mqtt][can]") {
    // Bus scan 2026-12-06: the WPM held 47.5 (0x0a06) and 55.5 (0x0013), et_dec_val (x10).
    CHECK(kProfileWpl9.dhwHalfDegreeStep);
    CHECK_FALSE(kProfileGeneric.dhwHalfDegreeStep);
    CHECK_FALSE(kProfileWpl17.dhwHalfDegreeStep);
    CHECK_FALSE(kProfileWpl13e.dhwHalfDegreeStep);
    const bool wpl9 = std::strcmp(HA_DEVICE_MODEL_STR, "wpl9") == 0;
    const std::string step = wpl9 ? "0.5" : "1";
    for (size_t i : {0U, 1U}) {
        REQUIRE(std::strncmp(writableNumbers[i].signalName, "EINSTELL_SPEICHERSOLLTEMP", 25) == 0);
        resetDiscoveryState();
        publishWritableNumberDiscovery(writableNumbers[i], true);
        CHECK(mqttFindPayload("homeassistant/number/heatingpump/").find("\"step\":" + step + ",") != std::string::npos);
    }
    resetDiscoveryState();
    publishClimateDiscoveries();
    CHECK(mqttFindPayload("climate/heatingpump/stiebel_climate_warmwasser/config").find("\"temp_step\":" + step + ",") !=
          std::string::npos);
    // other numbers keep their table step
    size_t room = WRITABLE_NUMBER_COUNT;
    for (size_t i = 0; i < WRITABLE_NUMBER_COUNT; i++)
        if (std::strcmp(writableNumbers[i].signalName, "RAUMSOLLTEMP_I") == 0) {
            room = i;
            break;
        }
    REQUIRE(room < WRITABLE_NUMBER_COUNT);
    CHECK(writableNumberStep(writableNumbers[room]) == writableNumbers[room].step);
    if (!wpl9) {
        resetDiscoveryState();
        return;
    }
    // 47.5 is raw 475 (0x01db); 0x0a06 needs the extended index frame (0xfa).
    fake_can().sent.clear();
    CHECK(handleSetCommand("heatingpump/MANAGER/EINSTELL_SPEICHERSOLLTEMP2/set", "47.5"));
    REQUIRE(fake_can().sent.size() == 2);  // write + read-back request
    CHECK(fake_can().sent[0] == std::vector<uint8_t>{0x90, 0x00, 0xfa, 0x0a, 0x06, 0x01, 0xdb});
    // 0x0013 fits the short index: 55.5 is raw 555 (0x022b)
    fake_can().sent.clear();
    CHECK(handleSetCommand("heatingpump/MANAGER/EINSTELL_SPEICHERSOLLTEMP/set", "55.5"));
    REQUIRE(fake_can().sent.size() == 2);
    CHECK(fake_can().sent[0] == std::vector<uint8_t>{0x90, 0x00, 0x13, 0x02, 0x2b, 0, 0});
    resetDiscoveryState();
}
