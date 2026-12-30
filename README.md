# Hotel Reservation Manager

Console-based Hotel Reservation Manager written in C using a Hash Table (linear probing with tombstones), Merge Sort, Binary Search, and a Circular Array Waitlist Queue.

## Features

### Implemented
- **Add Reservation**: Generates reservation IDs (`RES-001`, ...), validates check-in date (`MM-DD-YY`), room type (`Standard`, `Deluxe`, `Suite`), days stay, customer name, 11-digit phone number, and discount (`None`, `PWD`, `Senior` at 20% off), and indexes reservations in the hash table.
- **Search Reservation (`searchReservation`)**:
  - Lookup by **Reservation ID** via Hash Table (`hashSearch`).
  - Lookup by **Customer Name** via Merge Sort + Binary Search (`mergeSort` + `binarySearchByName`), with selection when multiple reservations share a customer name.
- **Update Reservation (`updateReservation`)**: Menu-driven editing of check-in date, room type, days stay, customer name, phone number, and discount type with input validation and automatic billing recalculation.
- **Delete Reservation (`deleteReservation`)**: Confirmed deletion with hash table removal (`hashDelete`), array compaction, and hash index synchronization (`hashUpdateIndex` / `rebuildHashTable`).
- **Display Reservations**: Tabular view with Merge Sort by Customer Name, Check-in Date, or Default Order.
- **Waitlist Queue**: Circular array FIFO queue (`initQueue`, `isQueueEmpty`, `isQueueFull`, `enqueue`, `dequeue`, `displayQueue`) accessible from the Waitlist Queue menu.

### Pending Integration
- **Room Availability Check** in `addReservation()` (and availability re-validation hooks in `updateReservation()` / waitlist promotion in `deleteReservation()`).

## Build & Run

```bash
gcc -Wall -Wextra -std=c11 hotel_reservation.c -o hotel_reservation
./hotel_reservation
```
