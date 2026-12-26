/**
 * @file
 * @brief Network game switched off. Replaces net_sdl.c and net_gui.c of the engine. \n
 *        Wyłączona gra sieciowa. Zamiennik net_sdl.c i net_gui.c silnika.
 */

#include "doomtype.h"
#include "i_system.h"
#include "net_defs.h"
#include "net_gui.h"
#include "net_sdl.h"

/**
 * @brief Start of the network as a client or server: always fails. \n
 *        Start sieci jako klient albo serwer: zawsze nieudany.
 *
 * @return Always false. \n
 *         Zawsze false.
 */
static boolean NoNetwork(void)
{
    return false;
}

/**
 * @brief Sends a packet. Does nothing on the ESP32. \n
 *        Wysyła pakiet. Na ESP32 nic nie robi.
 *
 * @param[in] addr   Address. \n
 *                   Adres.
 * @param[in] packet Packet. \n
 *                   Pakiet.
 */
static void SendPacket(net_addr_t *addr, net_packet_t *packet) {}

/**
 * @brief Receives a packet. There never is one. \n
 *        Odbiera pakiet. Nigdy go nie ma.
 *
 * @param[out] addr   Not used. \n
 *                    Nieużywane.
 * @param[out] packet Not used. \n
 *                    Nieużywane.
 * @return            Always false. \n
 *                    Zawsze false.
 */
static boolean RecvPacket(net_addr_t **addr, net_packet_t **packet)
{
    return false;
}

/**
 * @brief Writes an address as text, here always empty. \n
 *        Zapisuje adres jako tekst, tu zawsze pusty.
 *
 * @param[in] addr       Address. \n
 *                       Adres.
 * @param[out] buffer    Place for the text. \n
 *                       Miejsce na tekst.
 * @param[in] buffer_len Buffer size. \n
 *                       Rozmiar bufora.
 */
static void AddrToString(net_addr_t *addr, char *buffer, int buffer_len)
{
    buffer[0] = '\0';
}

/**
 * @brief Frees an address. Does nothing on the ESP32. \n
 *        Zwalnia adres. Na ESP32 nic nie robi.
 *
 * @param[in] addr Address. \n
 *                 Adres.
 */
static void FreeAddress(net_addr_t *addr) {}

/**
 * @brief Converts text to an address. \n
 *        Zamienia tekst na adres.
 *
 * @param[in] address Text. \n
 *                    Tekst.
 * @return            Always NULL. \n
 *                    Zawsze NULL.
 */
static net_addr_t *ResolveAddress(const char *address)
{
    return NULL;
}

/// @brief Network module required by the engine. \n
/// Moduł sieci wymagany przez silnik.
net_module_t net_sdl_module =
{
    NoNetwork,
    NoNetwork,
    SendPacket,
    RecvPacket,
    AddrToString,
    FreeAddress,
    ResolveAddress,
};

/// @brief Waits for the start of a network game. Does nothing on the ESP32. \n
/// Czeka na start gry sieciowej. Na ESP32 nic nie robi.
void NET_WaitForLaunch(void) {}
