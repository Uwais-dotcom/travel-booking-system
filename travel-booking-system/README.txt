# TripWay: C-powered Travel Booking Website

This project uses:
- HTML for the homepage and forms
- CSS for styling
- C as the CGI backend that validates and saves bookings
- Apache to run the CGI program

## Important: this is not a C program that runs directly by double-clicking index.html

The browser must send booking forms to Apache, and Apache must execute the compiled C CGI program.

## Setup on Windows with XAMPP

1. Install and open XAMPP.
2. Copy the `travel-booking-system` folder into `C:\xampp\htdocs\`.
3. Copy `cgi-bin\booking.c` into `C:\xampp\cgi-bin\booking.c`.
4. Create the folder `C:\xampp\cgi-bin\data\` if it does not exist.
5. Compile the C file using the MSYS2 UCRT64 terminal:

   ```bash
   gcc booking.c -o booking.cgi
   ```

   Run this command from `C:\xampp\cgi-bin` (or compile using the full paths).
   The resulting executable must be named `booking.cgi`.

6. Enable CGI in Apache. In `C:\xampp\apache\conf\httpd.conf`, ensure these lines are enabled (remove `#` if present):

   ```apache
   LoadModule cgi_module modules/mod_cgi.so
   ```

   Add this configuration if there is no existing CGI configuration:

   ```apache
   ScriptAlias /cgi-bin/ "C:/xampp/cgi-bin/"

   <Directory "C:/xampp/cgi-bin">
       AllowOverride None
       Options +ExecCGI
       AddHandler cgi-script .cgi
       Require all granted
   </Directory>
   ```

   Do not add a second conflicting `ScriptAlias` if XAMPP already has one. If it already points to `C:/xampp/cgi-bin/`, keep it and only check the directory settings.

7. In the same Apache configuration, add this environment variable inside the CGI directory block or the server configuration:

   ```apache
   SetEnv TRAVEL_DATA_FILE "C:/xampp/cgi-bin/data/bookings.txt"
   ```

   Create the `data` folder before testing. Apache must have permission to create/write `bookings.txt` there.

8. Restart Apache from the XAMPP Control Panel.
9. Open:

   `http://localhost/travel-booking-system/`

## If you use MSYS2 UCRT64

The `gcc` compiler you installed can compile the CGI program. Compile it from the Apache CGI folder so the output lands where Apache expects it. If Apache cannot execute the resulting Windows executable, compile with the MinGW-w64 toolchain that matches your Apache environment and check the Apache error log.

## How it works

- The homepage is `index.html`.
- Each “Book this trip” button opens the C program with a trip ID.
- The C program checks remaining seats and displays a booking form.
- Submitting the form sends the passenger name, trip ID and seat count to the C program.
- The C program validates the request, calculates the total cost and saves the booking in `data/bookings.txt`.
- The “View all bookings” button asks the C program to display saved reservations.

## Reset the demo

Stop Apache, then delete `C:\xampp\cgi-bin\data\bookings.txt`. The next booking will recreate it and all routes will return to their original seat counts.

## Notes and limitations

This is a learning/demo project, not a production booking platform. It does not include user accounts, online payments, booking cancellation, database transactions or protection against simultaneous booking requests. For a real deployment, use a database and proper concurrency controls. The data file is stored outside the public website folder so visitors cannot download it.
