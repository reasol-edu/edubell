// Tests nativos de la validación de la configuración IP manual (ip_logic.h).
#include <unity.h>
#include <initializer_list>
#include "ip_logic.h"

void setUp(void) {}
void tearDown(void) {}

static void test_parse(void) {
  uint32_t v = 0;
  TEST_ASSERT_TRUE(ip_parse("192.168.1.5", v));
  TEST_ASSERT_EQUAL_HEX32(0xC0A80105, v);
  TEST_ASSERT_TRUE(ip_parse("255.255.255.255", v));
  for (const char *s : {"", "1.2.3", "1.2.3.", "1.2.3.4.", "1.2.3.4.5", "1..2.3", "256.1.1.1", "1.2.3.0004", " 1.2.3.4", "1.2.3.4 ", "a.b.c.d"})
    TEST_ASSERT_FALSE_MESSAGE(ip_parse(s, v), s);
}

static void test_mask(void) {
  TEST_ASSERT_TRUE(ip_mask_valid(0xFFFFFF00));
  TEST_ASSERT_TRUE(ip_mask_valid(0xFFFFFC00));
  TEST_ASSERT_TRUE(ip_mask_valid(0xFFFFFFFC));
  TEST_ASSERT_TRUE(ip_mask_valid(0xFF000000));
  for (uint32_t m : {0u, 0xFFFFFFFFu, 0xFFFFFFFEu, 0xFF00FF00u, 0x00FFFFFFu}) TEST_ASSERT_FALSE(ip_mask_valid(m));
}

static void check(IpError e, const char *ip, const char *mask, const char *gw, const char *dns) {
  TEST_ASSERT_EQUAL_INT((int)e, (int)ip_check(ip, mask, gw, dns));
}

static void test_check(void) {
  const char *M = "255.255.255.0";
  check(IpError::OK, "192.168.1.50", M, "192.168.1.1", "8.8.8.8");
  check(IpError::OK, "10.20.3.50", "255.255.252.0", "10.20.0.1", "10.20.0.1");   // puerta en otro /24 de la misma subred
  check(IpError::MASK, "192.168.1.50", "255.0.255.0", "192.168.1.1", "8.8.8.8");
  check(IpError::IP, "192.168.1.0", M, "192.168.1.1", "8.8.8.8");               // dirección de red
  check(IpError::IP, "192.168.1.255", M, "192.168.1.1", "8.8.8.8");             // difusión
  check(IpError::IP, "127.0.0.5", M, "127.0.0.1", "8.8.8.8");
  check(IpError::IP, "", M, "192.168.1.1", "8.8.8.8");
  check(IpError::GATEWAY, "192.168.1.50", M, "192.168.1.50", "8.8.8.8");        // la propia IP
  check(IpError::GATEWAY, "192.168.1.50", M, "", "8.8.8.8");
  check(IpError::GATEWAY_SUBNET, "192.168.1.50", M, "192.168.2.1", "8.8.8.8");
  check(IpError::DNS, "192.168.1.50", M, "192.168.1.1", "0.0.0.0");
  check(IpError::DNS, "192.168.1.50", M, "192.168.1.1", "");
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_parse);
  RUN_TEST(test_mask);
  RUN_TEST(test_check);
  return UNITY_END();
}
