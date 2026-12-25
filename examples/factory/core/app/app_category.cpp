#include "app_category.h"

const char *app_category_name(AppCategory category)
{
    switch (category) {
    case AppCategory::WiFi:      return "WiFi";
    case AppCategory::Bluetooth: return "Bluetooth";
    case AppCategory::RF:        return "RF";
    case AppCategory::IR:        return "IR";
    case AppCategory::NFC:       return "NFC";
    case AppCategory::USB:       return "USB";
    case AppCategory::GNSS:      return "GNSS";
    case AppCategory::Sensors:   return "Sensors";
    case AppCategory::Media:     return "Media";
    case AppCategory::Clock:     return "Clock";
    case AppCategory::Security:  return "Security";
    case AppCategory::Tools:     return "Tools";
    }
    return "Tools";
}
