#include <assert.h>
#include <string.h>

#include "WifiNetworkList.h"

int main() {
    WifiNetworkList networks;
    assert(networks.count() == 0);
    assert(!networks.append("", "password"));
    assert(networks.append("home", "secret1"));
    assert(networks.append("guest", "secret2"));
    assert(!networks.append("home", "duplicate"));
    assert(networks.count() == 2);
    assert(strcmp(networks.ssidAt(0), "home") == 0);

    // A newly configured network has first priority.
    assert(networks.addOrUpdate("office", "secret3"));
    assert(strcmp(networks.ssidAt(0), "office") == 0);
    assert(strcmp(networks.ssidAt(1), "home") == 0);
    assert(strcmp(networks.ssidAt(2), "guest") == 0);

    // Updating a saved network also refreshes its password and priority.
    assert(networks.addOrUpdate("home", "new-secret"));
    assert(strcmp(networks.ssidAt(0), "home") == 0);
    assert(strcmp(networks.passwordAt(0), "new-secret") == 0);
    assert(strcmp(networks.ssidAt(1), "office") == 0);

    assert(networks.moveToFront(2));
    assert(strcmp(networks.ssidAt(0), "guest") == 0);
    assert(!networks.moveToFront(3));
    assert(networks.removeAt(1));
    assert(strcmp(networks.ssidAt(1), "office") == 0);
    assert(!networks.removeAt(2));

    assert(networks.addOrUpdate("cafe", "p4"));
    assert(networks.addOrUpdate("lab", "p5"));
    assert(networks.addOrUpdate("hotel", "p6"));
    assert(networks.count() == WifiNetworkList::MAX_NETWORKS);
    assert(!networks.addOrUpdate("sixth", "p6"));
    assert(networks.addOrUpdate("office", "updated"));
    assert(strcmp(networks.passwordAt(0), "updated") == 0);
    assert(networks.count() == WifiNetworkList::MAX_NETWORKS);

    char maxSsid[WifiNetworkList::MAX_SSID_LENGTH + 1];
    memset(maxSsid, 's', sizeof(maxSsid) - 1);
    maxSsid[sizeof(maxSsid) - 1] = '\0';
    char longPassword[WifiNetworkList::MAX_PASSWORD_LENGTH + 1];
    memset(longPassword, 'p', sizeof(longPassword) - 1);
    longPassword[sizeof(longPassword) - 1] = '\0';
    WifiNetworkList limits;
    assert(limits.append(maxSsid, longPassword));
    char tooLongSsid[WifiNetworkList::MAX_SSID_LENGTH + 2];
    memset(tooLongSsid, 's', sizeof(tooLongSsid) - 1);
    tooLongSsid[sizeof(tooLongSsid) - 1] = '\0';
    assert(!limits.addOrUpdate(tooLongSsid, "password"));
    char tooLongPassword[WifiNetworkList::MAX_PASSWORD_LENGTH + 2];
    memset(tooLongPassword, 'p', sizeof(tooLongPassword) - 1);
    tooLongPassword[sizeof(tooLongPassword) - 1] = '\0';
    assert(!limits.addOrUpdate("another", tooLongPassword));
}
