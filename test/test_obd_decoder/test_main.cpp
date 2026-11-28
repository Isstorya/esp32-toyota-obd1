#include <unity.h>

#include "obd_decoder.h"

namespace {

uint8_t packet[TOYOTA_MAX_BYTES];

void clearPacket() {
  for (uint8_t i = 0; i < TOYOTA_MAX_BYTES; ++i) packet[i] = 0;
}

}  // namespace

void setUp() { clearPacket(); }
void tearDown() {}

void test_field_validity_scalars() {
  TEST_ASSERT_FALSE(obdFieldValid(0, 0));
  TEST_ASSERT_TRUE(obdFieldValid(0, 1));
  TEST_ASSERT_TRUE(obdFieldValid(OBD_INJ, 6));
  TEST_ASSERT_TRUE(obdFieldValid(OBD_MAP, 6));
  TEST_ASSERT_FALSE(obdFieldValid(OBD_ECT, 6));
  TEST_ASSERT_TRUE(obdFieldValid(OBD_ECT, 7));
  TEST_ASSERT_FALSE(obdFieldValid(OBD_SPD, 8));
  TEST_ASSERT_FALSE(obdFieldValid(10, 15));

  packet[0] = 42;
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 42.0f, decodeObdValue(0, packet, 1));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, decodeObdValue(0, packet, 0));
}

void test_field_validity_flags() {
  TEST_ASSERT_FALSE(obdFieldValid(OBD_FLAG_ASE, 11));
  TEST_ASSERT_TRUE(obdFieldValid(OBD_FLAG_ASE, 12));
  TEST_ASSERT_TRUE(obdFieldValid(OBD_FLAG_ENRICH, 12));
  TEST_ASSERT_FALSE(obdFieldValid(OBD_FLAG_STARTER, 12));
  TEST_ASSERT_TRUE(obdFieldValid(OBD_FLAG_STARTER, 13));
  TEST_ASSERT_FALSE(obdFieldValid(OBD_FLAG_NEUTRAL, 13));
  TEST_ASSERT_TRUE(obdFieldValid(OBD_FLAG_NEUTRAL, 14));
  TEST_ASSERT_FALSE(obdFieldValid(OBD_FLAG_MIXTURE1, 14));
  TEST_ASSERT_TRUE(obdFieldValid(OBD_FLAG_MIXTURE1, 15));
  TEST_ASSERT_TRUE(obdFieldValid(OBD_FLAG_MIXTURE2, 15));
}

void test_full_packet() {
  packet[OBD_INJ] = 16;
  packet[OBD_IGN] = 100;
  packet[OBD_IAC] = 128;
  packet[OBD_RPM] = 40;
  packet[OBD_MAP] = 10;
  packet[OBD_ECT] = 180;
  packet[OBD_TPS] = 90;
  packet[OBD_SPD] = 50;
  packet[OBD_OXSENS] = 23;

  TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.0f,
                           decodeObdValue(OBD_INJ, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 17.0f,
                           decodeObdValue(OBD_IGN, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 50.1952f,
                           decodeObdValue(OBD_IAC, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1000.0f,
                           decodeObdValue(OBD_RPM, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 20.0f,
                           decodeObdValue(OBD_MAP, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 40.0f,
                           decodeObdValue(OBD_ECT, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 50.0f,
                           decodeObdValue(OBD_TPS, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 50.0f,
                           decodeObdValue(OBD_SPD, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.44921875f,
                           decodeObdValue(OBD_OXSENS, packet, 15));
}

void test_short_packet_has_no_negative_temperature() {
  packet[OBD_INJ] = 16;
  packet[OBD_ECT] = 0;

  TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.0f,
                           decodeObdValue(OBD_INJ, packet, 6));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f,
                           decodeObdValue(OBD_ECT, packet, 6));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f,
                           decodeObdValue(OBD_SPD, packet, 6));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f,
                           decodeObdValue(OBD_FLAG_COLD, packet, 6));
}

void test_empty_packet() {
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f,
                           decodeObdValue(OBD_RPM, packet, 0));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f,
                           decodeObdValue(OBD_ECT, packet, 0));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 9999.99f,
                           decodeObdValue(OBD_FLAG_MIXTURE2 + 1, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 9999.99f,
                           decodeObdValue(OBD_RPM, nullptr, 15));
}

void test_ect_segments() {
  const uint8_t samples[] = {0, 5, 15, 39, 82, 135, 180, 210, 228, 237, 243, 255};
  const float expected[] = {
      -70.0f, -60.0f, -40.0f, -20.0f, 0.0f, 20.0f,
      40.0f,  60.0f,  80.0f,  99.0f,  122.0f, 239.6f};

  for (uint8_t i = 0; i < sizeof(samples); ++i) {
    packet[OBD_ECT] = samples[i];
    TEST_ASSERT_FLOAT_WITHIN(0.01f, expected[i],
                             decodeObdValue(OBD_ECT, packet, 15));
  }
}

void test_flags() {
  packet[11] = (1u << 0) | (1u << 1) | (1u << 4) | (1u << 5) | (1u << 6);
  packet[12] = (1u << 0) | (1u << 1) | (1u << 2);
  packet[13] = (1u << 3);
  packet[14] = (1u << 4) | (1u << 5);

  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
                           decodeObdValue(OBD_FLAG_ASE, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
                           decodeObdValue(OBD_FLAG_COLD, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
                           decodeObdValue(OBD_FLAG_KNOCK, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
                           decodeObdValue(OBD_FLAG_O2_LOOP, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
                           decodeObdValue(OBD_FLAG_ENRICH, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
                           decodeObdValue(OBD_FLAG_STARTER, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
                           decodeObdValue(OBD_FLAG_IDLE, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
                           decodeObdValue(OBD_FLAG_AC, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
                           decodeObdValue(OBD_FLAG_NEUTRAL, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
                           decodeObdValue(OBD_FLAG_MIXTURE1, packet, 15));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
                           decodeObdValue(OBD_FLAG_MIXTURE2, packet, 15));
}

void test_fuel_flow_factor() {
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.18f, fuelFlowFactor(6.0f, 1));
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.12f, fuelFlowFactor(4.0f, 1));
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.24f, fuelFlowFactor(4.0f, 2));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_field_validity_scalars);
  RUN_TEST(test_field_validity_flags);
  RUN_TEST(test_full_packet);
  RUN_TEST(test_short_packet_has_no_negative_temperature);
  RUN_TEST(test_empty_packet);
  RUN_TEST(test_ect_segments);
  RUN_TEST(test_flags);
  RUN_TEST(test_fuel_flow_factor);
  return UNITY_END();
}
