#include "BluettiConfig.h"
#include "MQTT.h"
#include "PayloadParser.h"
#include "BWifi.h"
#include "BTooth.h"
#include "utils.h"

static bool acSeenOn = false;
static bool acKeepOnPaused = false;
static uint8_t acKeepOnRetries = 0;
static unsigned long acKeepOnLastCmd = 0;
static int16_t lastBatteryPercent = -1;
static int16_t lastAcOutputPower = -1;
static int16_t lastDcOutputPower = -1;
static float lastAcInputVoltage = -1.0f;
static int8_t lastAcOutputOn = -1;
static int8_t lastDcOutputOn = -1;

static bool sendBoolFieldCommand(enum field_names field, uint8_t value) {
  for (int i = 0; i < (int)(sizeof(bluetti_device_command) / sizeof(device_field_data_t)); i++) {
    if (bluetti_device_command[i].f_name != field) {
      continue;
    }
    bt_command_t command;
    command.prefix = 0x01;
    command.field_update_cmd = 0x06;
    command.page = bluetti_device_command[i].f_page;
    command.offset = bluetti_device_command[i].f_offset;
    command.len = swap_bytes(value);
    command.check_sum = modbus_crc((uint8_t*)&command, 6);
    sendBTCommand(command);
    return true;
  }
  return false;
}

static void sendAcOutputBle(uint8_t value) {
  if (!sendBoolFieldCommand(AC_OUTPUT_ON, value)) {
    return;
  }
  acKeepOnLastCmd = millis();
  AddtoMsgView(String(millis()) + ": AC_OUTPUT_ON=" + String(value) +
               (acKeepOnPaused ? " (keep-on paused)" : ""));
  Serial.printf("[AC] sent AC_OUTPUT_ON=%u paused=%d retries=%u\n",
                value, acKeepOnPaused, acKeepOnRetries);
}

void sendAcOutputCommand(uint8_t on) {
  uint8_t value = on ? 1 : 0;
  if (value) {
    acKeepOnPaused = false;
    acKeepOnRetries = 0;
  } else {
    acKeepOnPaused = true;
  }
  sendAcOutputBle(value);
}

void sendDcOutputCommand(uint8_t on) {
  uint8_t value = on ? 1 : 0;
  if (!sendBoolFieldCommand(DC_OUTPUT_ON, value)) {
    return;
  }
  AddtoMsgView(String(millis()) + ": DC_OUTPUT_ON=" + String(value));
  Serial.printf("[DC] sent DC_OUTPUT_ON=%u\n", value);
}

int8_t getAcOutputOn() { return lastAcOutputOn; }
int8_t getDcOutputOn() { return lastDcOutputOn; }
int16_t getBatteryPercent() { return lastBatteryPercent; }
int16_t getAcOutputPower() { return lastAcOutputPower; }
int16_t getDcOutputPower() { return lastDcOutputPower; }
float getAcInputVoltage() { return lastAcInputVoltage; }
uint8_t getAcKeepOnRetries() { return acKeepOnRetries; }
unsigned long getAcKeepOnLastCmd() { return acKeepOnLastCmd; }
bool getAcSeenOn() { return acSeenOn; }
bool getAcKeepOnPaused() { return acKeepOnPaused; }

String getAcKeepOnStatus() {
#ifdef AC_OUTPUT_KEEP_ON
#ifdef AC_OUTPUT_KEEP_ON_ALWAYS
  String mode = "always";
#else
  String mode = "after first on";
#endif
  if (acKeepOnPaused) {
    return mode + ", paused (manual off)";
  }
  if (lastBatteryPercent < 0) {
    return mode + ", waiting for battery";
  }
  if (lastBatteryPercent < AC_OUTPUT_KEEP_ON_MIN_BATTERY) {
    return mode + ", skipped (battery " + String(lastBatteryPercent) +
           "% < " + String(AC_OUTPUT_KEEP_ON_MIN_BATTERY) + "%)";
  }
  if (lastAcOutputOn == 1) {
    return mode + ", AC on";
  }
  if (acKeepOnRetries > 0) {
    return mode + ", retrying " + String(acKeepOnRetries) + "/" +
           String(AC_OUTPUT_KEEP_ON_MAX_RETRIES);
  }
  return mode + ", watching";
#else
  return "disabled";
#endif
}

#ifdef AC_OUTPUT_KEEP_ON
static void handleAcOutputKeepOn(bool acOn) {
  if (acOn) {
    acSeenOn = true;
    acKeepOnRetries = 0;
    return;
  }
  if (acKeepOnPaused) {
    return;
  }
#ifndef AC_OUTPUT_KEEP_ON_ALWAYS
  if (!acSeenOn) {
    return;
  }
#endif
  if (lastBatteryPercent < 0) {
    return;
  }
  if (lastBatteryPercent < AC_OUTPUT_KEEP_ON_MIN_BATTERY) {
    AddtoMsgView(String(millis()) + ": AC keep-on skip, battery " + String(lastBatteryPercent));
    return;
  }
  if (acKeepOnRetries >= AC_OUTPUT_KEEP_ON_MAX_RETRIES) {
    if (millis() - acKeepOnLastCmd < AC_OUTPUT_KEEP_ON_RETRY_RESET_MS) {
      return;
    }
    acKeepOnRetries = 0;
  }
  if (acKeepOnLastCmd != 0 && millis() - acKeepOnLastCmd < AC_OUTPUT_KEEP_ON_RETRY_DELAY_MS) {
    return;
  }
  acKeepOnRetries++;
  sendAcOutputBle(1);
}
#endif


uint16_t parse_uint_field(uint8_t data[]) {
  return ((uint16_t)data[0] << 8) | (uint16_t)data[1];
}

bool parse_bool_field(uint8_t data[]) {
  return (data[1]) == 1;
}

float parse_decimal_field(uint8_t data[], uint8_t scale) {
  uint16_t raw_value = ((uint16_t)data[0] << 8) | (uint16_t)data[1];
  return (raw_value) / pow(10, scale);
}

float parse_version_field(uint8_t data[]) {

  uint16_t low = ((uint16_t)data[0] << 8) | (uint16_t)data[1];
  uint16_t high = ((uint16_t)data[2] << 8) | (uint16_t)data[3];
  long val = (low) | (high << 16);

  return (float)val / 100;
}

uint64_t parse_serial_field(uint8_t data[]) {

  uint16_t val1 = ((uint16_t)data[0] << 8) | (uint16_t)data[1];
  uint16_t val2 = ((uint16_t)data[2] << 8) | (uint16_t)data[3];
  uint16_t val3 = ((uint16_t)data[4] << 8) | (uint16_t)data[5];
  uint16_t val4 = ((uint16_t)data[6] << 8) | (uint16_t)data[7];

  uint64_t sn = ((((uint64_t)val1) | ((uint64_t)val2 << 16)) | ((uint64_t)val3 << 32)) | ((uint64_t)val4 << 48);

  return sn;
}

String parse_string_field(uint8_t data[]) {
  return String((char*)data);
}

// not implemented yet, leads to nothing
String parse_enum_field(uint8_t data[]){
    return "";
}

void parse_bluetooth_data(uint8_t page, uint8_t offset, uint8_t* pData, size_t length){
  char Byte_In_Hex_offset[3];
  char Byte_In_Hex_page[3];
  sprintf(Byte_In_Hex_offset, "%x", offset);
  sprintf(Byte_In_Hex_page, "%x", page);
  
    switch(pData[1]){
      // range request

    case 0x03:

      for (int i = 0; i < sizeof(bluetti_device_state) / sizeof(device_field_data_t); i++) {


            // filter fields not in range, reworked by https://github.com/AlexBurghardt
            // the original code didn't work completely and skipped some fields to be published
            if(
              // it's the correct page
              bluetti_device_state[i].f_page == page && 
              // data offset greater than or equal to page offset
              bluetti_device_state[i].f_offset >= offset &&
              // local offset does not exceed the page length, likely not needed because of the last condition check
              ((2* ((int)bluetti_device_state[i].f_offset - (int)offset)) + HEADER_SIZE) <= length &&
              // local offset + data size do not exceed the page length
              ((2* ((int)bluetti_device_state[i].f_offset - (int)offset + bluetti_device_state[i].f_size)) + HEADER_SIZE) <= length
            ){
    
                uint8_t data_start = (2* ((int)bluetti_device_state[i].f_offset - (int)offset)) + HEADER_SIZE;
                uint8_t data_end = (data_start + 2 * bluetti_device_state[i].f_size);
                uint8_t data_payload_field[data_end - data_start];
                
                int p_index = 0;
                for (int i=data_start; i<= data_end; i++){
                      data_payload_field[p_index] = pData[i-1];
                      p_index++;
                }

                switch (bluetti_device_state[i].f_type){
                 
                  case UINT_FIELD: {
                    uint16_t uintVal = parse_uint_field(data_payload_field);
                    publishTopic(bluetti_device_state[i].f_name, String(uintVal));
                    if (bluetti_device_state[i].f_name == TOTAL_BATTERY_PERCENT) {
                      lastBatteryPercent = (int16_t)uintVal;
                    } else if (bluetti_device_state[i].f_name == AC_OUTPUT_POWER) {
                      lastAcOutputPower = (int16_t)uintVal;
                    } else if (bluetti_device_state[i].f_name == DC_OUTPUT_POWER) {
                      lastDcOutputPower = (int16_t)uintVal;
                    }
                    break;
                  }
    
                  case BOOL_FIELD: {
                    bool on = parse_bool_field(data_payload_field);
                    publishTopic(bluetti_device_state[i].f_name, String((int)on));
                    if (bluetti_device_state[i].f_name == AC_OUTPUT_ON) {
                      lastAcOutputOn = on ? 1 : 0;
#ifdef AC_OUTPUT_KEEP_ON
                      handleAcOutputKeepOn(on);
#endif
                    } else if (bluetti_device_state[i].f_name == DC_OUTPUT_ON) {
                      lastDcOutputOn = on ? 1 : 0;
                    }
                    break;
                  }
    
                  case DECIMAL_FIELD: {
                    float decVal = parse_decimal_field(data_payload_field, bluetti_device_state[i].f_scale);
                    publishTopic(bluetti_device_state[i].f_name, String(decVal, 2));
                    if (bluetti_device_state[i].f_name == AC_INPUT_VOLTAGE) {
                      lastAcInputVoltage = decVal;
                    }
                    break;
                  }
    
                  case SN_FIELD:  
                    char sn[16];
                    sprintf(sn, "%lld", parse_serial_field(data_payload_field));
                    publishTopic(bluetti_device_state[i].f_name, String(sn));
                    break;
    
                  case VERSION_FIELD:
                    publishTopic(bluetti_device_state[i].f_name, String(parse_version_field(data_payload_field),2) );    
                    break;

                  case STRING_FIELD:
                    publishTopic(bluetti_device_state[i].f_name, parse_string_field(data_payload_field));
                    break;
                  // doesn't work yet, not implemented further
                  case ENUM_FIELD:
                    publishTopic(bluetti_device_state[i].f_name, parse_enum_field(data_payload_field));
                    break;
                  default:
                    break;
                  
                }
                
            }
            else{
              /* causes way too many messages, for debugging only
              //AddtoMsgView(String(millis()) + ": skip filtered field: "+ Byte_In_Hex_page + " offset: " + Byte_In_Hex_offset);
              */
            }
        }
        
        break; 
      case 0x06:
        AddtoMsgView(String(millis()) + ":skip 0x06 request! page: " + Byte_In_Hex_page + " offset: " + Byte_In_Hex_offset);
        break;
      default:
        AddtoMsgView(String(millis()) + ":skip unknow request! page: " + Byte_In_Hex_page + " offset: " + Byte_In_Hex_offset);
        break;

    }
    
}
