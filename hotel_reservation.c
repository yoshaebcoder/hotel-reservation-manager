#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_RESERVATIONS 100
#define HASH_TABLE_SIZE 211 // Prime number > 2x MAX_RESERVATIONS to minimize collisions
#define MAX_WAITLIST 50

/* ====== STRUCTURES ====== */

typedef struct {
	char reservationId[50];
	char checkInDate[50]; // MM-DD-YY
	char roomType[50];
	int daysStay;
	int roomNumber;
	char customerName[50];
	char phoneNumber[12];
	char discountType[50];
	float subtotal;
	float discountAmt;
	float totalDue;
} Reservation;

// Hash table slot state for linear probing with tombstones
typedef enum {
	HASH_EMPTY = 0,
	HASH_OCCUPIED = 1,
	HASH_DELETED = 2
} HashSlotState;

// Hash table entry mapping reservationId -> index in reservations[]
typedef struct {
	char key[50];
	int arrayIndex;
	HashSlotState state;
} HashEntry;

// Sort options for Merge Sort display
typedef enum {
	SORT_BY_NAME = 1,
	SORT_BY_CHECKIN_DATE = 2
} SortCriteria;

typedef struct {
	char customerName[50];
	char phoneNumber[12];
	char checkInDate[50]; // MM-DD-YY
	char roomType[50];
	int daysStay;
} WaitlistEntry;

typedef struct {
	WaitlistEntry items[MAX_WAITLIST];
	int front;
	int rear;
	int count;
} WaitlistQueue;

// Create an array of structures and count of reservations
Reservation reservations[MAX_RESERVATIONS];
int reservationCount = 0;
int nextReservationId = 1;

HashEntry hashTable[HASH_TABLE_SIZE];
WaitlistQueue waitlist;

/* ====== FORWARD DECLARATIONS ====== */

// CRUD FUNCTIONS
void addReservation();
void searchReservation();
void updateReservation(int reservationIndex);
void deleteReservation(int reservationIndex);
void displayReservations();

// HASH TABLE FUNCTIONS
void initHashTable();
unsigned int hashFunction(const char *key);
int hashInsert(const char *reservationId, int arrayIndex);
int hashSearch(const char *reservationId);
int hashDelete(const char *reservationId);
int hashUpdateIndex(const char *reservationId, int newArrayIndex);
void rebuildHashTable();

// SORTING & SEARCHING ALGORITHMS
int compareStringsIgnoreCase(const char *a, const char *b);
void toUpperCaseStr(char *str);
int dateToSortKey(const char *dateStr);
int compareReservations(int idxA, int idxB, SortCriteria criteria);
void merge(int indices[], int left, int mid, int right, SortCriteria criteria);
void mergeSort(int indices[], int left, int right, SortCriteria criteria);
int binarySearchByName(const int sortedIndices[], int count, const char *targetName);

// WAITLIST QUEUE FUNCTIONS
void initQueue();
int isQueueEmpty();
int isQueueFull();
int enqueue(WaitlistEntry entry);
int dequeue(WaitlistEntry *outEntry);
void displayQueue();
void manageWaitlist();

// OTHER FUNCTIONS
void seedReservations();
void clearInputBuffer();
float getRoomRate(const char *roomType);
void recalculateTotals(Reservation *r);
void printReservationDetails(const Reservation *r);

int main() {

	initHashTable();
	initQueue();
	seedReservations();

	int choice;

	do {

		printf("\n||=== HOTEL RESERVATION MANAGER ===||\n");
		printf("[1] Add Reservation\n");
		printf("[2] Search / Manage Reservation\n");
		printf("[3] Display Reservations\n");
		printf("[4] Waitlist Queue\n");
		printf("[5] Exit Program\n");
		printf("Please enter your choice: ");

		if (scanf("%d", &choice) != 1 || choice > 5 || choice < 1) {
			printf("Invalid Input: Please Enter a valid integer.\n");
			while (getchar() != '\n');
			choice = 0;
			continue;
		}

		switch(choice){
			case 1: {
				printf("\n|| === Add Reservation ===||\n");
				addReservation();
				break;
			}
			case 2: {
				printf("\n||=== Search Reservation ===||\n");
				searchReservation();
				break;
			}
			case 3: {
				printf("\n||=== Display Reservations ===||\n");
				displayReservations();
				break;
			}
			case 4: {
				printf("\n||=== Waitlist Queue ===||\n");
				manageWaitlist();
				break;
			}
			case 5: {
				printf("\nExiting Program...\n");
				break;
			}
		}

	} while(choice != 5);

	return 0;
}

/* === CRUD FUNCTIONS === */
void addReservation() {

	int roomChoice = 0;
	int hasDiscount = 0;
	int discountChoice = 0;
	float roomRate = 0.0f;

	if (reservationCount >= MAX_RESERVATIONS) {
		printf("Storage full: cannot hold more reservations in memory.\n");
		return;
	}

	Reservation r = {0};

	// 1. Generate reservation ID
	snprintf(r.reservationId, sizeof(r.reservationId), "RES-%03d", nextReservationId++);

	// 2. Ask for check-in date
	do {
		int mm = 0, dd = 0, yy = 0;
		int validDate = 0;

		printf("Check-in Date (MM-DD-YY): ");
		if (scanf("%49s", r.checkInDate) == 1 && strlen(r.checkInDate) == 8) {
			if (sscanf(r.checkInDate, "%2d-%2d-%2d", &mm, &dd, &yy) == 3 &&
				r.checkInDate[2] == '-' && r.checkInDate[5] == '-' &&
				mm >= 1 && mm <= 12 && dd >= 1 && dd <= 31 && yy >= 0 && yy <= 99) {
				validDate = 1;
			}
		}
		while (getchar() != '\n');

		if (!validDate) {
			printf("Invalid Input: Use valid MM-DD-YY format (e.g., 01-10-27).\n");
			r.checkInDate[0] = '\0';
		}
	} while (strlen(r.checkInDate) == 0);

	// 3. Ask for room type with prices
	do {
		printf("\nSelect Room Type:\n");
		printf("[1] Standard - PHP 2,500.00 / night\n");
		printf("[2] Deluxe   - PHP 2,500.00 / night\n");
		printf("[3] Suite    - PHP 4,000.00 / night\n");
		printf("Enter Choice: ");

		if (scanf("%d", &roomChoice) != 1 || roomChoice < 1 || roomChoice > 3) {
			printf("Invalid Input: Please enter 1, 2, or 3.\n");
			while (getchar() != '\n');
			roomChoice = 0;
		}
	} while (roomChoice < 1 || roomChoice > 3);

	if (roomChoice == 1) {
		strcpy(r.roomType, "Standard");
		roomRate = 2500.0f;
	} else if (roomChoice == 2) {
		strcpy(r.roomType, "Deluxe");
		roomRate = 2500.0f;
	} else {
		strcpy(r.roomType, "Suite");
		roomRate = 4000.0f;
	}

	// 4. Ask for days stay
	do {
		printf("Days Stay: ");
		if (scanf("%d", &r.daysStay) != 1 || r.daysStay <= 0) {
			printf("Invalid Input: Please enter a positive number of days.\n");
			while (getchar() != '\n');
			r.daysStay = 0;
		}
	} while (r.daysStay <= 0);

	// 5. Check for available rooms

	// TODO: bali parang validation dito need.
	//       (1) based on room type check mo isang room kung occupied ba sya sa date-range na i rereserve. for example if 5 days reservation and so sample i ccheck mo from feb 5-10 kung occupied ba. if yes then check mo next room until ma check mo lahat
	//       (2) if may room na hindi occupied at the given date-range, set mo ung room na un as roomNumber ng reservation. if all occupied then ask mo if gusto nila i QUEUE sila for that day in case na ma free up or return to menu if ayaw na

	// 6. Ask for customer name
	do {
		printf("Customer Name: ");
		if (scanf(" %49[^\n]", r.customerName) != 1 || strlen(r.customerName) == 0) {
			printf("Invalid Input: Please enter a customer name.\n");
			while (getchar() != '\n');
			r.customerName[0] = '\0';
		}
	} while (strlen(r.customerName) == 0);

	// 7. Ask for phone number
	do {
		int validPhone = 1;
		printf("Phone Number (11 digits): ");
		if (scanf("%11s", r.phoneNumber) != 1 || strlen(r.phoneNumber) != 11) {
			validPhone = 0;
		} else {
			for (int i = 0; i < 11; i++) {
				if (r.phoneNumber[i] < '0' || r.phoneNumber[i] > '9') {
					validPhone = 0;
					break;
				}
			}
		}
		while (getchar() != '\n');

		if (!validPhone) {
			printf("Invalid Input: Please enter an 11-digit phone number.\n");
			r.phoneNumber[0] = '\0';
		}
	} while (strlen(r.phoneNumber) != 11);

	// 8 & 9. Discount eligibility and type
	do {
		printf("\nAre you eligible for a discount?\n");
		printf("[1] Yes (20%% off)\n");
		printf("[2] No\n");
		printf("Enter Choice: ");

		if (scanf("%d", &hasDiscount) != 1 || (hasDiscount != 1 && hasDiscount != 2)) {
			printf("Invalid input. Enter 1 for Yes or 2 for No.\n");
			while (getchar() != '\n');
			hasDiscount = 0;
		}
	} while (hasDiscount != 1 && hasDiscount != 2);

	if (hasDiscount == 2) {
		strcpy(r.discountType, "None");
	} else {
		do {
			printf("\nSelect Discount Type:\n");
			printf("[1] PWD (20%% off)\n");
			printf("[2] Senior (20%% off)\n");
			printf("Enter Discount Type: ");

			if (scanf("%d", &discountChoice) != 1 || (discountChoice != 1 && discountChoice != 2)) {
				printf("Invalid input. Enter 1 for PWD or 2 for Senior.\n");
				while (getchar() != '\n');
				discountChoice = 0;
			}
		} while (discountChoice != 1 && discountChoice != 2);

		if (discountChoice == 1) {
			strcpy(r.discountType, "PWD");
		} else {
			strcpy(r.discountType, "Senior");
		}
	}

	// 10. Computation
	r.subtotal = roomRate * r.daysStay;
	if (hasDiscount == 1) {
		r.discountAmt = r.subtotal * 0.20f;
	} else {
		r.discountAmt = 0.0f;
	}
	r.totalDue = r.subtotal - r.discountAmt;

	int newIndex = reservationCount;
	reservations[reservationCount++] = r;
	if (!hashInsert(r.reservationId, newIndex)) {
		printf("Warning: Reservation %s could not be indexed for quick lookup.\n", r.reservationId);
	}
	printf("Reservation added (ID: %s).\n", r.reservationId);
}

// DONE: Search Reservation — implemented O(1) Reservation ID lookup via hashSearch() and Customer Name lookup via mergeSort(..., SORT_BY_NAME) + binarySearchByName() (with duplicate-name selection).
void searchReservation() {
	if (reservationCount == 0) {
		printf("No reservations found.\n");
		return;
	}

	int searchChoice = 0;
	do {
		printf("Search By:\n");
		printf("[1] Reservation ID (Hash Table Lookup)\n");
		printf("[2] Customer Name (Merge Sort + Binary Search)\n");
		printf("[3] Return to Menu\n");
		printf("Enter Choice: ");

		if (scanf("%d", &searchChoice) != 1 || searchChoice < 1 || searchChoice > 3) {
			printf("Invalid Input: Enter 1, 2, or 3.\n");
			clearInputBuffer();
			searchChoice = 0;
		} else {
			clearInputBuffer();
		}
	} while (searchChoice < 1 || searchChoice > 3);

	if (searchChoice == 3) {
		return;
	}

	int foundIndex = -1;

	if (searchChoice == 1) {
		char targetId[50] = {0};
		printf("Enter Reservation ID (e.g., RES-001): ");
		if (scanf("%49s", targetId) != 1) {
			clearInputBuffer();
			printf("Invalid Input: Could not read Reservation ID.\n");
			return;
		}
		clearInputBuffer();

		foundIndex = hashSearch(targetId);
		if (foundIndex < 0 || foundIndex >= reservationCount) {
			printf("No reservation found with ID '%s'.\n", targetId);
			return;
		}
	} else {
		char targetName[50] = {0};
		do {
			printf("Enter Customer Name: ");
			if (fgets(targetName, sizeof(targetName), stdin) == NULL) {
				return;
			}
			// Clear overflow characters if line was longer than buffer
			if (strchr(targetName, '\n') == NULL) {
				clearInputBuffer();
			}
			// Strip trailing newline/carriage return/spaces
			size_t len = strlen(targetName);
			while (len > 0 && (targetName[len - 1] == '\n' || targetName[len - 1] == '\r' || targetName[len - 1] == ' ' || targetName[len - 1] == '\t')) {
				targetName[--len] = '\0';
			}
			// Trim leading whitespace
			char *startPtr = targetName;
			while (*startPtr == ' ' || *startPtr == '\t') {
				startPtr++;
			}
			if (startPtr != targetName) {
				memmove(targetName, startPtr, strlen(startPtr) + 1);
			}

			if (strlen(targetName) == 0) {
				printf("Invalid Input: Please enter a customer name.\n");
			}
		} while (strlen(targetName) == 0);

		int sortedIndices[MAX_RESERVATIONS];
		for (int i = 0; i < reservationCount; i++) {
			sortedIndices[i] = i;
		}

		mergeSort(sortedIndices, 0, reservationCount - 1, SORT_BY_NAME);
		int matchPos = binarySearchByName(sortedIndices, reservationCount, targetName);

		if (matchPos == -1) {
			printf("No reservation found for customer '%s'.\n", targetName);
			return;
		}

		// Expand around matchPos in case multiple reservations share the same customer name
		int rangeStart = matchPos;
		int rangeEnd = matchPos;
		while (rangeStart > 0 &&
			compareStringsIgnoreCase(reservations[sortedIndices[rangeStart - 1]].customerName, targetName) == 0) {
			rangeStart--;
		}
		while (rangeEnd + 1 < reservationCount &&
			compareStringsIgnoreCase(reservations[sortedIndices[rangeEnd + 1]].customerName, targetName) == 0) {
			rangeEnd++;
		}

		int matchCount = rangeEnd - rangeStart + 1;
		if (matchCount == 1) {
			foundIndex = sortedIndices[matchPos];
		} else {
			printf("\nFound %d reservations for '%s':\n", matchCount, targetName);
			for (int i = 0; i < matchCount; i++) {
				Reservation r = reservations[sortedIndices[rangeStart + i]];
				printf("[%d] %s | Room %d (%s) | Check-In: %s | %d day(s) | Total: PHP %.2f\n",
					i + 1,
					r.reservationId,
					r.roomNumber,
					r.roomType,
					r.checkInDate,
					r.daysStay,
					r.totalDue
				);
			}
			printf("[0] Cancel / Return to Menu\n");

			int pick = -1;
			do {
				printf("Select reservation (0-%d): ", matchCount);
				if (scanf("%d", &pick) != 1 || pick < 0 || pick > matchCount) {
					printf("Invalid Input: Enter a number from 0 to %d.\n", matchCount);
					clearInputBuffer();
					pick = -1;
				} else {
					clearInputBuffer();
				}
			} while (pick < 0 || pick > matchCount);

			if (pick == 0) {
				return;
			}
			foundIndex = sortedIndices[rangeStart + (pick - 1)];
		}
	}

	if (foundIndex < 0 || foundIndex >= reservationCount) {
		printf("No matching reservation selected/found.\n");
		return;
	}

	printReservationDetails(&reservations[foundIndex]);

	int action = 0;
	do {
		printf("\nManage Reservation %s:\n", reservations[foundIndex].reservationId);
		printf("[1] Update Reservation\n");
		printf("[2] Delete Reservation\n");
		printf("[3] Return to Menu\n");
		printf("Enter Choice: ");

		if (scanf("%d", &action) != 1 || action < 1 || action > 3) {
			printf("Invalid Input: Enter 1, 2, or 3.\n");
			clearInputBuffer();
			action = 0;
		} else {
			clearInputBuffer();
		}
	} while (action < 1 || action > 3);

	switch (action) {
		case 1:
			updateReservation(foundIndex);
			break;
		case 2:
			deleteReservation(foundIndex);
			break;
		case 3:
			break;
	}
}

// DONE: Update Reservation — implemented menu-driven field updates with input validation and billing recalculation (hashTable remains valid since reservationId and index are unchanged).
void updateReservation(int reservationIndex) {
	if (reservationIndex < 0 || reservationIndex >= reservationCount) {
		printf("Error: Invalid reservation index.\n");
		return;
	}

	// Note: Hash table keys are based on reservationId (immutable), and reservationIndex
	// does not change during an update, so hashTable entries remain valid.
	Reservation *r = &reservations[reservationIndex];
	int fieldChoice = 0;

	do {
		printf("\n||=== Update Reservation (%s) ===||\n", r->reservationId);
		printf("[1] Check-in Date   (Current: %s)\n", r->checkInDate);
		printf("[2] Room Type       (Current: %s)\n", r->roomType);
		printf("[3] Days Stay       (Current: %d)\n", r->daysStay);
		printf("[4] Customer Name   (Current: %s)\n", r->customerName);
		printf("[5] Phone Number    (Current: %s)\n", r->phoneNumber);
		printf("[6] Discount Type   (Current: %s)\n", r->discountType);
		printf("[7] Done / Return to Menu\n");
		printf("Select field to update: ");

		if (scanf("%d", &fieldChoice) != 1 || fieldChoice < 1 || fieldChoice > 7) {
			printf("Invalid Input: Enter a number from 1 to 7.\n");
			clearInputBuffer();
			fieldChoice = 0;
			continue;
		}
		clearInputBuffer();

		switch (fieldChoice) {
			case 1: {
				char newDate[50] = {0};
				int validDate = 0;
				do {
					int mm = 0, dd = 0, yy = 0;
					validDate = 0;

					printf("New Check-in Date (MM-DD-YY): ");
					if (scanf("%49s", newDate) == 1 && strlen(newDate) == 8) {
						if (isdigit((unsigned char)newDate[0]) && isdigit((unsigned char)newDate[1]) &&
							newDate[2] == '-' &&
							isdigit((unsigned char)newDate[3]) && isdigit((unsigned char)newDate[4]) &&
							newDate[5] == '-' &&
							isdigit((unsigned char)newDate[6]) && isdigit((unsigned char)newDate[7]) &&
							sscanf(newDate, "%2d-%2d-%2d", &mm, &dd, &yy) == 3 &&
							mm >= 1 && mm <= 12 && dd >= 1 && dd <= 31 && yy >= 0 && yy <= 99) {
							validDate = 1;
						}
					}
					clearInputBuffer();

					if (!validDate) {
						printf("Invalid Input: Use valid MM-DD-YY format (e.g., 01-10-27).\n");
						newDate[0] = '\0';
					}
				} while (!validDate);

				// TODO (Room Availability Integration): Re-validate room availability for the new date range if needed.
				strcpy(r->checkInDate, newDate);
				printf("Check-in Date updated to %s.\n", r->checkInDate);
				break;
			}
			case 2: {
				int roomChoice = 0;
				do {
					printf("\nSelect New Room Type:\n");
					printf("[1] Standard - PHP 2,500.00 / night\n");
					printf("[2] Deluxe   - PHP 2,500.00 / night\n");
					printf("[3] Suite    - PHP 4,000.00 / night\n");
					printf("Enter Choice: ");

					if (scanf("%d", &roomChoice) != 1 || roomChoice < 1 || roomChoice > 3) {
						printf("Invalid Input: Please enter 1, 2, or 3.\n");
						clearInputBuffer();
						roomChoice = 0;
					} else {
						clearInputBuffer();
					}
				} while (roomChoice < 1 || roomChoice > 3);

				if (roomChoice == 1) {
					strcpy(r->roomType, "Standard");
				} else if (roomChoice == 2) {
					strcpy(r->roomType, "Deluxe");
				} else {
					strcpy(r->roomType, "Suite");
				}

				// TODO (Room Availability Integration): Re-assign roomNumber if room type changes.
				recalculateTotals(r);
				printf("Room Type updated to %s. Updated Total Due: PHP %.2f\n", r->roomType, r->totalDue);
				break;
			}
			case 3: {
				int newDays = 0;
				do {
					printf("New Days Stay: ");
					if (scanf("%d", &newDays) != 1 || newDays <= 0) {
						printf("Invalid Input: Please enter a positive number of days.\n");
						clearInputBuffer();
						newDays = 0;
					} else {
						clearInputBuffer();
					}
				} while (newDays <= 0);

				// TODO (Room Availability Integration): Re-validate room availability for the extended/changed stay.
				r->daysStay = newDays;
				recalculateTotals(r);
				printf("Days Stay updated to %d. Updated Total Due: PHP %.2f\n", r->daysStay, r->totalDue);
				break;
			}
			case 4: {
				char newName[50] = {0};
				do {
					printf("New Customer Name: ");
					if (fgets(newName, sizeof(newName), stdin) == NULL) {
						break;
					}
					if (strchr(newName, '\n') == NULL) {
						clearInputBuffer();
					}
					size_t len = strlen(newName);
					while (len > 0 && (newName[len - 1] == '\n' || newName[len - 1] == '\r' || newName[len - 1] == ' ' || newName[len - 1] == '\t')) {
						newName[--len] = '\0';
					}
					char *startPtr = newName;
					while (*startPtr == ' ' || *startPtr == '\t') {
						startPtr++;
					}
					if (startPtr != newName) {
						memmove(newName, startPtr, strlen(startPtr) + 1);
					}

					if (strlen(newName) == 0) {
						printf("Invalid Input: Please enter a customer name.\n");
					}
				} while (strlen(newName) == 0);

				if (strlen(newName) > 0) {
					strcpy(r->customerName, newName);
					printf("Customer Name updated to %s.\n", r->customerName);
				}
				break;
			}
			case 5: {
				char phoneBuf[50] = {0};
				int validPhone = 0;
				do {
					validPhone = 1;
					printf("New Phone Number (11 digits): ");
					if (scanf("%49s", phoneBuf) != 1 || strlen(phoneBuf) != 11) {
						validPhone = 0;
					} else {
						for (int i = 0; i < 11; i++) {
							if (phoneBuf[i] < '0' || phoneBuf[i] > '9') {
								validPhone = 0;
								break;
							}
						}
					}
					clearInputBuffer();

					if (!validPhone) {
						printf("Invalid Input: Please enter an 11-digit phone number.\n");
						phoneBuf[0] = '\0';
					}
				} while (!validPhone);

				strcpy(r->phoneNumber, phoneBuf);
				printf("Phone Number updated to %s.\n", r->phoneNumber);
				break;
			}
			case 6: {
				int hasDiscount = 0;
				do {
					printf("\nAre you eligible for a discount?\n");
					printf("[1] Yes (20%% off)\n");
					printf("[2] No\n");
					printf("Enter Choice: ");

					if (scanf("%d", &hasDiscount) != 1 || (hasDiscount != 1 && hasDiscount != 2)) {
						printf("Invalid input. Enter 1 for Yes or 2 for No.\n");
						clearInputBuffer();
						hasDiscount = 0;
					} else {
						clearInputBuffer();
					}
				} while (hasDiscount != 1 && hasDiscount != 2);

				if (hasDiscount == 2) {
					strcpy(r->discountType, "None");
				} else {
					int discountChoice = 0;
					do {
						printf("\nSelect Discount Type:\n");
						printf("[1] PWD (20%% off)\n");
						printf("[2] Senior (20%% off)\n");
						printf("Enter Discount Type: ");

						if (scanf("%d", &discountChoice) != 1 || (discountChoice != 1 && discountChoice != 2)) {
							printf("Invalid input. Enter 1 for PWD or 2 for Senior.\n");
							clearInputBuffer();
							discountChoice = 0;
						} else {
							clearInputBuffer();
						}
					} while (discountChoice != 1 && discountChoice != 2);

					if (discountChoice == 1) {
						strcpy(r->discountType, "PWD");
					} else {
						strcpy(r->discountType, "Senior");
					}
				}

				recalculateTotals(r);
				printf("Discount Type updated to %s. Updated Total Due: PHP %.2f\n", r->discountType, r->totalDue);
				break;
			}
			case 7:
				printf("\nFinished updating reservation %s.\n", r->reservationId);
				printReservationDetails(r);
				break;
		}
	} while (fieldChoice != 7);
}

// DONE: Delete Reservation — implemented confirmed deletion with hashDelete(), shift-left compaction, and hashUpdateIndex()/rebuildHashTable() synchronization.
void deleteReservation(int reservationIndex) {
	if (reservationIndex < 0 || reservationIndex >= reservationCount) {
		printf("Error: Invalid reservation index.\n");
		return;
	}

	int confirm = 0;
	do {
		printf("\nAre you sure you want to delete reservation %s (%s, Check-in: %s)?\n",
			reservations[reservationIndex].reservationId,
			reservations[reservationIndex].customerName,
			reservations[reservationIndex].checkInDate);
		printf("[1] Yes, Delete\n");
		printf("[2] No, Cancel\n");
		printf("Enter Choice: ");

		if (scanf("%d", &confirm) != 1 || (confirm != 1 && confirm != 2)) {
			printf("Invalid Input: Enter 1 for Yes or 2 for No.\n");
			clearInputBuffer();
			confirm = 0;
		} else {
			clearInputBuffer();
		}
	} while (confirm != 1 && confirm != 2);

	if (confirm == 2) {
		printf("Deletion cancelled.\n");
		return;
	}

	char deletedId[50];
	strncpy(deletedId, reservations[reservationIndex].reservationId, sizeof(deletedId) - 1);
	deletedId[sizeof(deletedId) - 1] = '\0';

	// Remove deleted reservation from hash table (leaves tombstone so probe chains stay valid)
	hashDelete(deletedId);

	// Shift remaining reservations left to preserve default order and sync hash table indices
	int hashSyncOk = 1;
	for (int i = reservationIndex; i < reservationCount - 1; i++) {
		reservations[i] = reservations[i + 1];
		if (!hashUpdateIndex(reservations[i].reservationId, i)) {
			hashSyncOk = 0;
		}
	}

	reservationCount--;
	memset(&reservations[reservationCount], 0, sizeof(Reservation));

	if (!hashSyncOk) {
		rebuildHashTable();
	}

	// TODO (Waitlist Queue Integration): Check waitlist queue and promote next eligible customer if applicable.
	printf("Reservation %s deleted successfully.\n", deletedId);
}

/* === CRUD HELPER FUNCTIONS === */

void clearInputBuffer() {
	int c;
	while ((c = getchar()) != '\n' && c != EOF);
}

float getRoomRate(const char *roomType) {
	if (compareStringsIgnoreCase(roomType, "Standard") == 0) {
		return 2500.0f;
	}
	if (compareStringsIgnoreCase(roomType, "Deluxe") == 0) {
		return 2500.0f;
	}
	if (compareStringsIgnoreCase(roomType, "Suite") == 0) {
		return 4000.0f;
	}
	return 0.0f;
}

void recalculateTotals(Reservation *r) {
	float roomRate = getRoomRate(r->roomType);
	r->subtotal = roomRate * r->daysStay;
	if (compareStringsIgnoreCase(r->discountType, "None") != 0) {
		r->discountAmt = r->subtotal * 0.20f;
	} else {
		r->discountAmt = 0.0f;
	}
	r->totalDue = r->subtotal - r->discountAmt;
}

void printReservationDetails(const Reservation *r) {
	printf("\n+------------------------------------------+\n");
	printf("|           RESERVATION DETAILS            |\n");
	printf("+------------------------------------------+\n");
	printf("| Reservation ID : %-23s |\n", r->reservationId);
	printf("| Customer Name  : %-23.23s |\n", r->customerName);
	printf("| Phone Number   : %-23s |\n", r->phoneNumber);
	printf("| Room Number    : %-23d |\n", r->roomNumber);
	printf("| Room Type      : %-23s |\n", r->roomType);
	printf("| Check-in Date  : %-23s |\n", r->checkInDate);
	printf("| Days Stay      : %-23d |\n", r->daysStay);
	printf("| Discount Type  : %-23s |\n", r->discountType);
	printf("| Subtotal       : PHP %-19.2f |\n", r->subtotal);
	printf("| Discount Amt   : PHP %-19.2f |\n", r->discountAmt);
	printf("| Total Due      : PHP %-19.2f |\n", r->totalDue);
	printf("+------------------------------------------+\n");
}

void displayReservations() {
	if (reservationCount == 0) {
		printf("No reservations found.\n");
		return;
	}

	int sortChoice = 0;
	do {
		printf("Display Order:\n");
		printf("[1] Sort by Customer Name\n");
		printf("[2] Sort by Check-in Date\n");
		printf("[3] Default Order\n");
		printf("Enter Choice: ");

		if (scanf("%d", &sortChoice) != 1 || sortChoice < 1 || sortChoice > 3) {
			printf("Invalid Input: Enter 1, 2, or 3.\n");
			while (getchar() != '\n');
			sortChoice = 0;
		}
	} while (sortChoice < 1 || sortChoice > 3);

	// Sort an array of indices so reservations[] and hashTable indices remain untouched
	int indices[MAX_RESERVATIONS];
	for (int i = 0; i < reservationCount; i++) {
		indices[i] = i;
	}

	if (sortChoice == 1 || sortChoice == 2) {
		mergeSort(indices, 0, reservationCount - 1, (SortCriteria)sortChoice);
	}

	printf("\n+-----+---------+-------+----------+----------------------+-------------+----------+------+----------+------------+\n");
	printf("| No. | ID      | Room  | Type     | Customer Name        | Phone       | Check-In | Days | Discount | Total Due  |\n");
	printf("+-----+---------+-------+----------+----------------------+-------------+----------+------+----------+------------+\n");

	for (int i = 0; i < reservationCount; i++) {
		Reservation r = reservations[indices[i]];
		printf("| %3d | %-7s | %5d | %-8s | %-20.20s | %-11s | %-8s | %4d | %-8s | %10.2f |\n",
			i + 1,
			r.reservationId,
			r.roomNumber,
			r.roomType,
			r.customerName,
			r.phoneNumber,
			r.checkInDate,
			r.daysStay,
			r.discountType,
			r.totalDue
		);
	}

	printf("+-----+---------+-------+----------+----------------------+-------------+----------+------+----------+------------+\n");
	printf("Total Reservations: %d\n", reservationCount);
}

/* === HASH TABLE FUNCTIONS === */

void initHashTable() {
	for (int i = 0; i < HASH_TABLE_SIZE; i++) {
		hashTable[i].key[0] = '\0';
		hashTable[i].arrayIndex = -1;
		hashTable[i].state = HASH_EMPTY;
	}
}

// DJB2 hash function mapped to [0, HASH_TABLE_SIZE - 1]
unsigned int hashFunction(const char *key) {
	unsigned long hash = 5381;
	int c;
	while ((c = (unsigned char)*key++) != 0) {
		hash = ((hash << 5) + hash) + (unsigned long)toupper(c);
	}
	return (unsigned int)(hash % HASH_TABLE_SIZE);
}

// Inserts (reservationId -> arrayIndex) using linear probing; returns 1 on success, 0 if full
int hashInsert(const char *reservationId, int arrayIndex) {
	unsigned int idx = hashFunction(reservationId);
	int firstDeleted = -1;

	for (int i = 0; i < HASH_TABLE_SIZE; i++) {
		unsigned int probe = (idx + (unsigned int)i) % HASH_TABLE_SIZE;

		if (hashTable[probe].state == HASH_OCCUPIED) {
			if (compareStringsIgnoreCase(hashTable[probe].key, reservationId) == 0) {
				hashTable[probe].arrayIndex = arrayIndex;
				return 1;
			}
		} else if (hashTable[probe].state == HASH_DELETED) {
			if (firstDeleted == -1) {
				firstDeleted = (int)probe;
			}
		} else {
			int target = (firstDeleted != -1) ? firstDeleted : (int)probe;
			strncpy(hashTable[target].key, reservationId, sizeof(hashTable[target].key) - 1);
			hashTable[target].key[sizeof(hashTable[target].key) - 1] = '\0';
			toUpperCaseStr(hashTable[target].key);
			hashTable[target].arrayIndex = arrayIndex;
			hashTable[target].state = HASH_OCCUPIED;
			return 1;
		}
	}

	if (firstDeleted != -1) {
		strncpy(hashTable[firstDeleted].key, reservationId, sizeof(hashTable[firstDeleted].key) - 1);
		hashTable[firstDeleted].key[sizeof(hashTable[firstDeleted].key) - 1] = '\0';
		toUpperCaseStr(hashTable[firstDeleted].key);
		hashTable[firstDeleted].arrayIndex = arrayIndex;
		hashTable[firstDeleted].state = HASH_OCCUPIED;
		return 1;
	}

	return 0;
}

// Returns array index in reservations[] if found, or -1 if not found
int hashSearch(const char *reservationId) {
	unsigned int idx = hashFunction(reservationId);

	for (int i = 0; i < HASH_TABLE_SIZE; i++) {
		unsigned int probe = (idx + (unsigned int)i) % HASH_TABLE_SIZE;

		if (hashTable[probe].state == HASH_EMPTY) {
			return -1;
		}
		if (hashTable[probe].state == HASH_OCCUPIED &&
			compareStringsIgnoreCase(hashTable[probe].key, reservationId) == 0) {
			return hashTable[probe].arrayIndex;
		}
	}

	return -1;
}

// Marks an entry as deleted (tombstone) so probing chains remain intact; returns 1 if removed
int hashDelete(const char *reservationId) {
	unsigned int idx = hashFunction(reservationId);

	for (int i = 0; i < HASH_TABLE_SIZE; i++) {
		unsigned int probe = (idx + (unsigned int)i) % HASH_TABLE_SIZE;

		if (hashTable[probe].state == HASH_EMPTY) {
			return 0;
		}
		if (hashTable[probe].state == HASH_OCCUPIED &&
			compareStringsIgnoreCase(hashTable[probe].key, reservationId) == 0) {
			hashTable[probe].key[0] = '\0';
			hashTable[probe].arrayIndex = -1;
			hashTable[probe].state = HASH_DELETED;
			return 1;
		}
	}

	return 0;
}

// Updates the stored reservations[] index for an existing reservationId; returns 1 if updated
int hashUpdateIndex(const char *reservationId, int newArrayIndex) {
	unsigned int idx = hashFunction(reservationId);

	for (int i = 0; i < HASH_TABLE_SIZE; i++) {
		unsigned int probe = (idx + (unsigned int)i) % HASH_TABLE_SIZE;

		if (hashTable[probe].state == HASH_EMPTY) {
			return 0;
		}
		if (hashTable[probe].state == HASH_OCCUPIED &&
			compareStringsIgnoreCase(hashTable[probe].key, reservationId) == 0) {
			hashTable[probe].arrayIndex = newArrayIndex;
			return 1;
		}
	}

	return 0;
}

// Convenience helper to rebuild the entire hash table from reservations[0..reservationCount-1]
void rebuildHashTable() {
	initHashTable();
	for (int i = 0; i < reservationCount; i++) {
		hashInsert(reservations[i].reservationId, i);
	}
}

/* === SORTING & SEARCHING ALGORITHMS === */

// Portable case-insensitive string comparison
int compareStringsIgnoreCase(const char *a, const char *b) {
	while (*a != '\0' && *b != '\0') {
		int ca = tolower((unsigned char)*a);
		int cb = tolower((unsigned char)*b);
		if (ca != cb) {
			return ca - cb;
		}
		a++;
		b++;
	}
	return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

void toUpperCaseStr(char *str) {
	for (int i = 0; str[i] != '\0'; i++) {
		str[i] = (char)toupper((unsigned char)str[i]);
	}
}

// Converts MM-DD-YY into YYMMDD integer so chronological comparison works accurately
int dateToSortKey(const char *dateStr) {
	int mm = 0, dd = 0, yy = 0;
	if (sscanf(dateStr, "%2d-%2d-%2d", &mm, &dd, &yy) == 3) {
		return yy * 10000 + mm * 100 + dd;
	}
	return 0;
}

int compareReservations(int idxA, int idxB, SortCriteria criteria) {
	const Reservation *a = &reservations[idxA];
	const Reservation *b = &reservations[idxB];
	int cmp = 0;

	switch (criteria) {
		case SORT_BY_NAME:
			cmp = compareStringsIgnoreCase(a->customerName, b->customerName);
			break;
		case SORT_BY_CHECKIN_DATE: {
			int dateA = dateToSortKey(a->checkInDate);
			int dateB = dateToSortKey(b->checkInDate);
			if (dateA < dateB) cmp = -1;
			else if (dateA > dateB) cmp = 1;
			break;
		}
	}

	// Tie-breaker by Reservation ID for deterministic ordering
	if (cmp == 0) {
		cmp = compareStringsIgnoreCase(a->reservationId, b->reservationId);
	}
	return cmp;
}

void merge(int indices[], int left, int mid, int right, SortCriteria criteria) {
	int leftLen = mid - left + 1;
	int rightLen = right - mid;

	int leftArr[MAX_RESERVATIONS];
	int rightArr[MAX_RESERVATIONS];

	for (int i = 0; i < leftLen; i++) {
		leftArr[i] = indices[left + i];
	}
	for (int j = 0; j < rightLen; j++) {
		rightArr[j] = indices[mid + 1 + j];
	}

	int i = 0, j = 0, k = left;
	while (i < leftLen && j < rightLen) {
		if (compareReservations(leftArr[i], rightArr[j], criteria) <= 0) {
			indices[k++] = leftArr[i++];
		} else {
			indices[k++] = rightArr[j++];
		}
	}

	while (i < leftLen) {
		indices[k++] = leftArr[i++];
	}
	while (j < rightLen) {
		indices[k++] = rightArr[j++];
	}
}

void mergeSort(int indices[], int left, int right, SortCriteria criteria) {
	if (left >= right) {
		return;
	}
	int mid = left + (right - left) / 2;
	mergeSort(indices, left, mid, criteria);
	mergeSort(indices, mid + 1, right, criteria);
	merge(indices, left, mid, right, criteria);
}

// Binary search over sortedIndices (sorted by SORT_BY_NAME); returns position in sortedIndices or -1
int binarySearchByName(const int sortedIndices[], int count, const char *targetName) {
	int low = 0;
	int high = count - 1;

	while (low <= high) {
		int mid = low + (high - low) / 2;
		int cmp = compareStringsIgnoreCase(reservations[sortedIndices[mid]].customerName, targetName);

		if (cmp == 0) {
			return mid;
		} else if (cmp < 0) {
			low = mid + 1;
		} else {
			high = mid - 1;
		}
	}

	return -1;
}

/* === SEED SAMPLE VALUES (FOR TESTING) === */
void seedReservations() {
	if (reservationCount > 0) {
		return;
	}

	Reservation sample[3] = {
		{"RES-001", "01-10-27", "Deluxe",   2, 101, "Juan Dela Cruz", "09171234567", "None",   5000.0f,    0.0f, 5000.0f},
		{"RES-002", "01-12-27", "Suite",    3, 204, "Maria Santos",   "09189876543", "Senior", 12000.0f, 2400.0f, 9600.0f},
		{"RES-003", "01-15-27", "Standard", 1, 105, "Pedro Reyes",    "09195551234", "PWD",    2500.0f,  500.0f, 2000.0f}
	};

	for (int i = 0; i < 3 && reservationCount < MAX_RESERVATIONS; i++) {
		int idx = reservationCount;
		reservations[reservationCount++] = sample[i];
		hashInsert(reservations[idx].reservationId, idx);
	}

	nextReservationId = reservationCount + 1;
}

/* === WAITLIST QUEUE FUNCTIONS === */
// DONE: Waitlist Queue (enqueue, dequeue, isQueueEmpty, isQueueFull, displayQueue)

void initQueue() {
	waitlist.front = 0;
	waitlist.rear = -1;
	waitlist.count = 0;
}

int isQueueEmpty() {
	return waitlist.count == 0;
}

int isQueueFull() {
	return waitlist.count == MAX_WAITLIST;
}

int enqueue(WaitlistEntry entry) {
	if (isQueueFull()) {
		return 0;
	}
	waitlist.rear = (waitlist.rear + 1) % MAX_WAITLIST;
	waitlist.items[waitlist.rear] = entry;
	waitlist.count++;
	return 1;
}

int dequeue(WaitlistEntry *outEntry) {
	if (isQueueEmpty()) {
		return 0;
	}
	if (outEntry != NULL) {
		*outEntry = waitlist.items[waitlist.front];
	}
	waitlist.front = (waitlist.front + 1) % MAX_WAITLIST;
	waitlist.count--;
	return 1;
}

void displayQueue() {
	if (isQueueEmpty()) {
		printf("Waitlist queue is empty.\n");
		return;
	}

	printf("\n+-----+----------------------+-------------+----------+----------+------+\n");
	printf("| Pos | Customer Name        | Phone       | Check-In | Type     | Days |\n");
	printf("+-----+----------------------+-------------+----------+----------+------+\n");

	for (int i = 0; i < waitlist.count; i++) {
		int idx = (waitlist.front + i) % MAX_WAITLIST;
		WaitlistEntry e = waitlist.items[idx];
		printf("| %3d | %-20.20s | %-11s | %-8s | %-8s | %4d |\n",
			i + 1,
			e.customerName,
			e.phoneNumber,
			e.checkInDate,
			e.roomType,
			e.daysStay
		);
	}

	printf("+-----+----------------------+-------------+----------+----------+------+\n");
	printf("Total in Waitlist: %d\n", waitlist.count);
}

void manageWaitlist() {
	int choice = 0;

	do {
		printf("\n[1] Enqueue Customer\n");
		printf("[2] Dequeue Next Customer\n");
		printf("[3] View Waitlist Queue\n");
		printf("[4] Return to Menu\n");
		printf("Enter Choice: ");

		if (scanf("%d", &choice) != 1 || choice < 1 || choice > 4) {
			printf("Invalid Input: Enter a number from 1 to 4.\n");
			clearInputBuffer();
			choice = 0;
			continue;
		}
		clearInputBuffer();

		switch (choice) {
			case 1: {
				if (isQueueFull()) {
					printf("Waitlist queue is full.\n");
					break;
				}

				WaitlistEntry entry = {0};

				// Check-in date
				int validDate = 0;
				do {
					int mm = 0, dd = 0, yy = 0;
					validDate = 0;

					printf("Check-in Date (MM-DD-YY): ");
					if (scanf("%49s", entry.checkInDate) == 1 && strlen(entry.checkInDate) == 8) {
						if (isdigit((unsigned char)entry.checkInDate[0]) && isdigit((unsigned char)entry.checkInDate[1]) &&
							entry.checkInDate[2] == '-' &&
							isdigit((unsigned char)entry.checkInDate[3]) && isdigit((unsigned char)entry.checkInDate[4]) &&
							entry.checkInDate[5] == '-' &&
							isdigit((unsigned char)entry.checkInDate[6]) && isdigit((unsigned char)entry.checkInDate[7]) &&
							sscanf(entry.checkInDate, "%2d-%2d-%2d", &mm, &dd, &yy) == 3 &&
							mm >= 1 && mm <= 12 && dd >= 1 && dd <= 31 && yy >= 0 && yy <= 99) {
							validDate = 1;
						}
					}
					clearInputBuffer();

					if (!validDate) {
						printf("Invalid Input: Use valid MM-DD-YY format (e.g., 01-10-27).\n");
						entry.checkInDate[0] = '\0';
					}
				} while (!validDate);

				// Room type
				int roomChoice = 0;
				do {
					printf("\nSelect Room Type:\n");
					printf("[1] Standard\n");
					printf("[2] Deluxe\n");
					printf("[3] Suite\n");
					printf("Enter Choice: ");

					if (scanf("%d", &roomChoice) != 1 || roomChoice < 1 || roomChoice > 3) {
						printf("Invalid Input: Please enter 1, 2, or 3.\n");
						clearInputBuffer();
						roomChoice = 0;
					} else {
						clearInputBuffer();
					}
				} while (roomChoice < 1 || roomChoice > 3);

				if (roomChoice == 1) {
					strcpy(entry.roomType, "Standard");
				} else if (roomChoice == 2) {
					strcpy(entry.roomType, "Deluxe");
				} else {
					strcpy(entry.roomType, "Suite");
				}

				// Days stay
				do {
					printf("Days Stay: ");
					if (scanf("%d", &entry.daysStay) != 1 || entry.daysStay <= 0) {
						printf("Invalid Input: Please enter a positive number of days.\n");
						clearInputBuffer();
						entry.daysStay = 0;
					} else {
						clearInputBuffer();
					}
				} while (entry.daysStay <= 0);

				// Customer name
				do {
					printf("Customer Name: ");
					if (scanf(" %49[^\n]", entry.customerName) != 1 || strlen(entry.customerName) == 0) {
						printf("Invalid Input: Please enter a customer name.\n");
						clearInputBuffer();
						entry.customerName[0] = '\0';
					} else {
						clearInputBuffer();
					}
				} while (strlen(entry.customerName) == 0);

				// Phone number
				char phoneBuf[50] = {0};
				int validPhone = 0;
				do {
					validPhone = 1;
					printf("Phone Number (11 digits): ");
					if (scanf("%49s", phoneBuf) != 1 || strlen(phoneBuf) != 11) {
						validPhone = 0;
					} else {
						for (int i = 0; i < 11; i++) {
							if (phoneBuf[i] < '0' || phoneBuf[i] > '9') {
								validPhone = 0;
								break;
							}
						}
					}
					clearInputBuffer();

					if (!validPhone) {
						printf("Invalid Input: Please enter an 11-digit phone number.\n");
						phoneBuf[0] = '\0';
					}
				} while (!validPhone);

				strcpy(entry.phoneNumber, phoneBuf);

				if (enqueue(entry)) {
					printf("Added %s to waitlist (Position: %d).\n", entry.customerName, waitlist.count);
				} else {
					printf("Waitlist queue is full.\n");
				}
				break;
			}
			case 2: {
				WaitlistEntry served = {0};
				if (!dequeue(&served)) {
					printf("Waitlist queue is empty.\n");
				} else {
					printf("\nDequeued customer from waitlist:\n");
					printf("Name         : %s\n", served.customerName);
					printf("Phone        : %s\n", served.phoneNumber);
					printf("Room Type    : %s\n", served.roomType);
					printf("Check-in Date: %s\n", served.checkInDate);
					printf("Days Stay    : %d\n", served.daysStay);
				}
				break;
			}
			case 3:
				displayQueue();
				break;
			case 4:
				break;
		}
	} while (choice != 4);
}

