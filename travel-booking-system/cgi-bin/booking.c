/*
 * TripWay CGI backend
 * Compile as a CGI executable and place booking.cgi in Apache's cgi-bin folder.
 * Set TRAVEL_DATA_FILE to a writable file path for persistent bookings.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_BOOKINGS 500
#define NAME_SIZE 100
#define FORM_SIZE 4096

typedef struct {
    int id;
    const char *route;
    double price;
    int initialSeats;
} Trip;

typedef struct {
    int bookingId;
    char passengerName[NAME_SIZE];
    int tripId;
    int seatsBooked;
    double totalCost;
} Booking;

static Trip trips[] = {
    {101, "Lagos to Abuja", 45000.00, 15},
    {102, "Ibadan to Port Harcourt", 38000.00, 10},
    {103, "Osogbo to Lagos", 12000.00, 20}
};
#define TRIP_COUNT (sizeof(trips) / sizeof(trips[0]))

static const char *data_path(void) {
    const char *p = getenv("TRAVEL_DATA_FILE");
    return (p && *p) ? p : "bookings.txt";
}

static void html_escape(const char *s) {
    for (; *s; s++) {
        switch (*s) {
            case '&': fputs("&amp;", stdout); break;
            case '<': fputs("&lt;", stdout); break;
            case '>': fputs("&gt;", stdout); break;
            case '"': fputs("&quot;", stdout); break;
            case '\'': fputs("&#39;", stdout); break;
            default: putchar(*s);
        }
    }
}

static void page_start(const char *title) {
    printf("Content-Type: text/html; charset=UTF-8\r\n\r\n");
    puts("<!doctype html><html lang='en'><head><meta charset='UTF-8'>"
         "<meta name='viewport' content='width=device-width, initial-scale=1'>");
    printf("<title>");
    html_escape(title);
    puts(" | TripWay</title><link rel='stylesheet' href='/travel-booking-system/style.css'>"
         "<style>"
         ".result-wrap{max-width:850px;margin:55px auto;padding:0 22px}"
         ".result-box{background:white;border:1px solid #e4ebe6;border-radius:14px;padding:30px;box-shadow:0 12px 35px #1b3b270d}"
         ".result-box h1{font-size:30px;letter-spacing:-1px;margin:0 0 12px}"
         ".result-box p{color:#697771;line-height:1.7;font-size:14px}"
         ".field{margin:17px 0}.field label{display:block;font-size:12px;font-weight:700;margin-bottom:7px}"
         ".field input,.field select{width:100%;padding:13px;border:1px solid #dce5de;border-radius:7px;font:14px Arial;background:#fff}"
         ".result-button{display:inline-block;background:#176b50;color:white;border:0;padding:13px 18px;border-radius:7px;font-weight:700;cursor:pointer;text-decoration:none;margin:8px 8px 0 0}"
         ".result-button.secondary{background:#edf4ef;color:#176b50}"
         ".result-table{width:100%;border-collapse:collapse;margin-top:20px;font-size:13px}"
         ".result-table th,.result-table td{text-align:left;padding:12px 9px;border-bottom:1px solid #e4ebe6}"
         ".result-table th{color:#697771;font-size:11px}"
         ".success{color:#176b50;font-weight:700}.error{color:#a33b32;font-weight:700}"
         "@media(max-width:600px){.result-wrap{margin:30px auto}.result-box{padding:21px}.result-table{font-size:11px}.result-table th,.result-table td{padding:9px 5px}}"
         "</style></head><body><header class='site-header'><a class='brand' href='/index.html'><span class='brand-mark'>T</span> TripWay</a>"
         "<nav><a href='/index.html'>Home</a><a href='/index.html#trips'>Available Trips</a><a href='/index.html#bookings'>My Bookings</a></nav>"
         "<a class='nav-button' href='/index.html#trips'>Book a trip</a></header><main class='result-wrap'><section class='result-box'>");
}

static void page_end(void) {
    puts("</section></main><footer><a class='brand footer-brand' href='/index.html'><span class='brand-mark'>T</span> TripWay</a>"
         "<p>Simple Travel Booking System · Powered by C</p></footer></body></html>");
}

static void url_decode(char *s) {
    char *src = s, *dst = s;
    while (*src) {
        if (*src == '+') { *dst++ = ' '; src++; }
        else if (*src == '%' && isxdigit((unsigned char)src[1]) && isxdigit((unsigned char)src[2])) {
            char hex[3] = {src[1], src[2], '\0'};
            *dst++ = (char)strtol(hex, NULL, 16);
            src += 3;
        } else { *dst++ = *src++; }
    }
    *dst = '\0';
}

static void get_param(const char *form, const char *key, char *out, size_t out_size) {
    out[0] = '\0';
    if (!form) return;
    size_t key_len = strlen(key);
    const char *p = form;
    while (*p) {
        const char *end = strchr(p, '&');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        const char *eq = memchr(p, '=', len);
        if (eq && (size_t)(eq - p) == key_len && strncmp(p, key, key_len) == 0) {
            size_t value_len = len - (size_t)(eq + 1 - p);
            if (value_len >= out_size) value_len = out_size - 1;
            memcpy(out, eq + 1, value_len);
            out[value_len] = '\0';
            url_decode(out);
            return;
        }
        if (!end) break;
        p = end + 1;
    }
}

static int load_bookings(Booking *items, int capacity) {
    FILE *f = fopen(data_path(), "r");
    if (!f) return 0;
    int count = 0;
    while (count < capacity) {
        Booking b;
        char name[NAME_SIZE];
        int matched = fscanf(f, "%d|%99[^|]|%d|%d|%lf\n",
                             &b.bookingId, name, &b.tripId, &b.seatsBooked, &b.totalCost);
        if (matched != 5) break;
        strncpy(b.passengerName, name, NAME_SIZE - 1);
        b.passengerName[NAME_SIZE - 1] = '\0';
        items[count++] = b;
    }
    fclose(f);
    return count;
}

static int seats_left(int trip_id) {
    int remaining = -1;
    for (size_t i = 0; i < TRIP_COUNT; i++)
        if (trips[i].id == trip_id) remaining = trips[i].initialSeats;
    if (remaining < 0) return 0;
    Booking items[MAX_BOOKINGS];
    int n = load_bookings(items, MAX_BOOKINGS);
    for (int i = 0; i < n; i++)
        if (items[i].tripId == trip_id) remaining -= items[i].seatsBooked;
    return remaining;
}

static Trip *find_trip(int id) {
    for (size_t i = 0; i < TRIP_COUNT; i++)
        if (trips[i].id == id) return &trips[i];
    return NULL;
}

static void show_booking_form(int trip_id) {
    Trip *t = find_trip(trip_id);
    if (!t) {
        puts("<h1 class='error'>Trip not found</h1><p>The selected trip ID is not valid.</p>");
    } else {
        int left = seats_left(trip_id);
        printf("<p class='eyebrow'>RESERVE YOUR SEAT</p><h1>Book your trip</h1>");
        printf("<p><strong>");
        html_escape(t->route);
        printf("</strong> · ₦%.2f per seat · %d seat(s) remaining</p>", t->price, left);
        if (left <= 0) {
            puts("<p class='error'>Sorry, this trip is fully booked.</p>");
        } else {
            printf("<form method='post' action='/cgi-bin/booking.cgi'>"
                   "<input type='hidden' name='action' value='book'>"
                   "<input type='hidden' name='tripId' value='%d'>"
                   "<div class='field'><label for='name'>Passenger full name</label>"
                   "<input id='name' name='passengerName' maxlength='99' required></div>"
                   "<div class='field'><label for='seats'>Number of seats</label>"
                   "<input id='seats' name='seats' type='number' min='1' max='%d' value='1' required></div>"
                   "<button class='result-button' type='submit'>Confirm booking</button></form>",
                   trip_id, left);
        }
    }
    puts("<a class='result-button secondary' href='/index.html#trips'>Back to trips</a>");
}

static void create_booking(const char *form) {
    char name[NAME_SIZE], trip_text[30], seats_text[30];
    get_param(form, "passengerName", name, sizeof(name));
    get_param(form, "tripId", trip_text, sizeof(trip_text));
    get_param(form, "seats", seats_text, sizeof(seats_text));
    int trip_id = atoi(trip_text), seats = atoi(seats_text);
    Trip *t = find_trip(trip_id);

    /* Prevent file-format injection and reject blank names. */
    for (size_t i = 0; name[i]; i++)
        if (name[i] == '|' || name[i] == '\n' || name[i] == '\r') name[i] = ' ';
    if (!t || name[0] == '\0' || seats <= 0) {
        puts("<h1 class='error'>Booking not completed</h1><p>Enter a valid name, trip and seat count.</p>");
    } else {
        int left = seats_left(trip_id);
        Booking existing[MAX_BOOKINGS];
        int count = load_bookings(existing, MAX_BOOKINGS);
        if (count >= MAX_BOOKINGS) {
            puts("<h1 class='error'>Booking limit reached</h1><p>The demo booking file has reached its limit.</p>");
        } else if (seats > left) {
            printf("<h1 class='error'>Not enough seats available</h1><p>Only %d seat(s) remain on this route. Please go back and try again.</p>", left);
        } else {
            int next_id = 1001;
            for (int i = 0; i < count; i++)
                if (existing[i].bookingId >= next_id) next_id = existing[i].bookingId + 1;
            double total = seats * t->price;
            FILE *f = fopen(data_path(), "a");
            if (!f) {
                puts("<h1 class='error'>Could not save booking</h1><p>Check that the data file path exists and Apache has permission to write to it.</p>");
            } else {
                fprintf(f, "%d|%s|%d|%d|%.2f\n", next_id, name, trip_id, seats, total);
                fclose(f);
                printf("<p class='eyebrow'>BOOKING CONFIRMED</p><h1 class='success'>Your trip is booked!</h1>"
                       "<p>Thank you, ");
                html_escape(name);
                printf(". Your reservation has been saved.</p><p><strong>Booking ID:</strong> %d<br>"
                       "<strong>Route:</strong> ", next_id);
                html_escape(t->route);
                printf("<br><strong>Seats:</strong> %d<br><strong>Total amount:</strong> ₦%.2f</p>", seats, total);
            }
        }
    }
    puts("<a class='result-button' href='/index.html'>Return to home</a>"
         "<a class='result-button secondary' href='/cgi-bin/booking.cgi?action=list'>View bookings</a>");
}

static void show_bookings(void) {
    Booking items[MAX_BOOKINGS];
    int count = load_bookings(items, MAX_BOOKINGS);
    puts("<p class='eyebrow'>RESERVATION RECORDS</p><h1>Confirmed bookings</h1>");
    if (count == 0) {
        puts("<p>No bookings have been made yet.</p>");
    } else {
        puts("<div style='overflow-x:auto'><table class='result-table'><thead><tr>"
             "<th>Booking ID</th><th>Passenger</th><th>Route</th><th>Seats</th><th>Total</th>"
             "</tr></thead><tbody>");
        for (int i = 0; i < count; i++) {
            Trip *t = find_trip(items[i].tripId);
            printf("<tr><td>%d</td><td>", items[i].bookingId);
            html_escape(items[i].passengerName);
            printf("</td><td>");
            if (t) html_escape(t->route); else puts("Unknown");
            printf("</td><td>%d</td><td>₦%.2f</td></tr>", items[i].seatsBooked, items[i].totalCost);
        }
        puts("</tbody></table></div>");
    }
    puts("<a class='result-button' href='/index.html#trips'>Book another trip</a>"
         "<a class='result-button secondary' href='/index.html'>Home</a>");
}

int main(void) {
    char form[FORM_SIZE] = "";
    const char *method = getenv("REQUEST_METHOD");
    char action[30] = "", trip_text[30] = "";
    if (method && strcmp(method, "POST") == 0) {
        const char *length_text = getenv("CONTENT_LENGTH");
        int length = length_text ? atoi(length_text) : 0;
        if (length < 0) length = 0;
        if (length >= FORM_SIZE) length = FORM_SIZE - 1;
        if (length > 0) fread(form, 1, (size_t)length, stdin);
        form[length] = '\0';
    } else {
        const char *query = getenv("QUERY_STRING");
        if (query) strncpy(form, query, sizeof(form) - 1);
    }
    get_param(form, "action", action, sizeof(action));
    get_param(form, "tripId", trip_text, sizeof(trip_text));

    if (strcmp(action, "book") == 0 && method && strcmp(method, "POST") == 0) {
        page_start("Booking result");
        create_booking(form);
    } else if (strcmp(action, "book") == 0) {
        page_start("Book a trip");
        show_booking_form(atoi(trip_text));
    } else if (strcmp(action, "list") == 0) {
        page_start("My bookings");
        show_bookings();
    } else {
        page_start("Travel booking");
        puts("<h1>Welcome to TripWay</h1><p>Return to the home page to choose a trip.</p>"
             "<a class='result-button' href='/index.html'>Go to home</a>");
    }
    page_end();
    return 0;
}
