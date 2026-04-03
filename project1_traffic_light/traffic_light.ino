/*
 * Smart Traffic Light Controller
 * Manages two intersections with vehicle detection
 * Uses non-blocking millis() for concurrency simulation
 */

 #include <string.h>

 /* ========== STRUCTURES ========== */
 
 /**
  * struct TrafficLight - represents one intersection's lights
  * @red: pin for red LED
  * @yellow: pin for yellow LED
  * @green: pin for green LED
  * @state: current state (0=red, 1=green, 2=yellow)
  * @timer: timestamp of last state change
  */
 typedef struct TrafficLight {
     int red;
     int yellow;
     int green;
     int state;
     unsigned long timer;
 } TrafficLight;
 
 /**
  * struct TrafficData - stores traffic statistics
  * @vehicle_count: array of vehicle counts per intersection
  * @signal_states: array of current signal state strings
  * @total_vehicles: total vehicles detected
  * @data_count: number of data entries
  */
 typedef struct TrafficData {
     int vehicle_count[2];
     char signal_states[2][10];
     int total_vehicles;
     int data_count;
 } TrafficData;
 
 /* ========== GLOBAL OBJECTS ========== */
 
 TrafficLight intersection1;
 TrafficLight intersection2;
 TrafficData *traffic_data = NULL;
 
 /* Timing variables */
 unsigned long green_time_1 = 5000;
 unsigned long green_time_2 = 5000;
 unsigned long yellow_time = 2000;
 
 /* Button pins */
 const int button1 = 8;
 const int button2 = 9;
 
 /* Button state tracking */
 int last_button1 = LOW;
 int last_button2 = LOW;
 unsigned long last_debounce1 = 0;
 unsigned long last_debounce2 = 0;
 unsigned long debounce_delay = 50;
 
 /* Manual override */
 int manual_mode = 0;
 
 /* Menu display timer */
 unsigned long last_menu_display = 0;
 
 /* ========== FUNCTION PROTOTYPES ========== */
 
 void init_traffic_light(TrafficLight *tl, int r, int y, int g);
 void set_light(TrafficLight *tl, int state);
 void update_intersection(TrafficLight *tl, TrafficLight *other,
     unsigned long g_time);
 void log_traffic_data(void);
 void display_menu(void);
 void handle_serial_input(void);
 void check_buttons(void);
 void adjust_timing(void);
 
 /* ========== SETUP ========== */
 
 void setup()
 {
     Serial.begin(9600);
 
     /* Initialize intersection 1: pins 2, 3, 4 */
     init_traffic_light(&intersection1, 2, 3, 4);
 
     /* Initialize intersection 2: pins 5, 6, 7 */
     init_traffic_light(&intersection2, 5, 6, 7);
 
     /* Button inputs */
     pinMode(button1, INPUT);
     pinMode(button2, INPUT);
 
     /* Initialize traffic data */
     traffic_data = (TrafficData *)malloc(sizeof(TrafficData));
     if (traffic_data != NULL)
     {
         traffic_data->vehicle_count[0] = 0;
         traffic_data->vehicle_count[1] = 0;
         strcpy(traffic_data->signal_states[0], "RED");
         strcpy(traffic_data->signal_states[1], "RED");
         traffic_data->total_vehicles = 0;
         traffic_data->data_count = 0;
     }
 
     /* Start: intersection1 green, intersection2 red */
     set_light(&intersection1, 1);
     set_light(&intersection2, 0);
 
     Serial.println("=== Smart Traffic Light Controller ===");
     Serial.println("System initialized.");
     display_menu();
 }
 
 /* ========== MAIN LOOP ========== */
 
 void loop()
 {
     check_buttons();
     handle_serial_input();
 
     if (!manual_mode)
     {
         update_intersection(&intersection1, &intersection2, green_time_1);
         update_intersection(&intersection2, &intersection1, green_time_2);
     }
 
     /* Periodic status log every 10 seconds */
     if (millis() - last_menu_display > 10000)
     {
         log_traffic_data();
         last_menu_display = millis();
     }
 }
 
 /* ========== FUNCTIONS ========== */
 
 /**
  * init_traffic_light - initializes a traffic light struct and pins
  * @tl: pointer to TrafficLight struct
  * @r: red pin
  * @y: yellow pin
  * @g: green pin
  */
 void init_traffic_light(TrafficLight *tl, int r, int y, int g)
 {
     tl->red = r;
     tl->yellow = y;
     tl->green = g;
     tl->state = 0;
     tl->timer = millis();
 
     pinMode(r, OUTPUT);
     pinMode(y, OUTPUT);
     pinMode(g, OUTPUT);
 
     /* Start all off */
     digitalWrite(r, LOW);
     digitalWrite(y, LOW);
     digitalWrite(g, LOW);
 }
 
 /**
  * set_light - sets traffic light to a specific state
  * @tl: pointer to TrafficLight struct
  * @state: 0=red, 1=green, 2=yellow
  */
 void set_light(TrafficLight *tl, int state)
 {
     digitalWrite(tl->red, LOW);
     digitalWrite(tl->yellow, LOW);
     digitalWrite(tl->green, LOW);
 
     tl->state = state;
     tl->timer = millis();
 
     if (state == 0)
     {
         digitalWrite(tl->red, HIGH);
         if (traffic_data != NULL)
         {
             int idx = (tl == &intersection1) ? 0 : 1;
             strcpy(traffic_data->signal_states[idx], "RED");
         }
     }
     else if (state == 1)
     {
         digitalWrite(tl->green, HIGH);
         if (traffic_data != NULL)
         {
             int idx = (tl == &intersection1) ? 0 : 1;
             strcpy(traffic_data->signal_states[idx], "GREEN");
         }
     }
     else if (state == 2)
     {
         digitalWrite(tl->yellow, HIGH);
         if (traffic_data != NULL)
         {
             int idx = (tl == &intersection1) ? 0 : 1;
             strcpy(traffic_data->signal_states[idx], "YELLOW");
         }
     }
 }
 
 /**
  * update_intersection - non-blocking state machine for one intersection
  * @tl: this intersection
  * @other: the other intersection
  * @g_time: green duration for this intersection
  */
 void update_intersection(TrafficLight *tl, TrafficLight *other,
     unsigned long g_time)
 {
     unsigned long now = millis();
     unsigned long elapsed = now - tl->timer;
 
     if (tl->state == 1 && elapsed >= g_time)
     {
         set_light(tl, 2);
     }
     else if (tl->state == 2 && elapsed >= yellow_time)
     {
         set_light(tl, 0);
         set_light(other, 1);
     }
 }
 
 /**
  * check_buttons - reads push buttons with debounce for vehicle detection
  */
 void check_buttons(void)
 {
     int reading1 = digitalRead(button1);
     int reading2 = digitalRead(button2);
 
     if (reading1 != last_button1)
         last_debounce1 = millis();
     if (reading2 != last_button2)
         last_debounce2 = millis();
 
     if ((millis() - last_debounce1) > debounce_delay)
     {
         if (reading1 == HIGH && last_button1 == LOW)
         {
             if (traffic_data != NULL)
             {
                 traffic_data->vehicle_count[0]++;
                 traffic_data->total_vehicles++;
                 Serial.print("Vehicle detected at Intersection 1. Count: ");
                 Serial.println(traffic_data->vehicle_count[0]);
             }
         }
     }
 
     if ((millis() - last_debounce2) > debounce_delay)
     {
         if (reading2 == HIGH && last_button2 == LOW)
         {
             if (traffic_data != NULL)
             {
                 traffic_data->vehicle_count[1]++;
                 traffic_data->total_vehicles++;
                 Serial.print("Vehicle detected at Intersection 2. Count: ");
                 Serial.println(traffic_data->vehicle_count[1]);
             }
         }
     }
 
     last_button1 = reading1;
     last_button2 = reading2;
 
     adjust_timing();
 }
 
 /**
  * adjust_timing - dynamically adjusts green time based on traffic
  */
 void adjust_timing(void)
 {
     if (traffic_data == NULL)
         return;
 
     int c1 = traffic_data->vehicle_count[0];
     int c2 = traffic_data->vehicle_count[1];
 
     if (c1 > c2 + 3)
     {
         green_time_1 = 7000;
         green_time_2 = 4000;
     }
     else if (c2 > c1 + 3)
     {
         green_time_1 = 4000;
         green_time_2 = 7000;
     }
     else
     {
         green_time_1 = 5000;
         green_time_2 = 5000;
     }
 }
 
 /**
  * log_traffic_data - prints current traffic data to serial
  */
 void log_traffic_data(void)
 {
     if (traffic_data == NULL)
         return;
 
     traffic_data->data_count++;
     Serial.println("\n--- Traffic Log ---");
     Serial.print("Log Entry: ");
     Serial.println(traffic_data->data_count);
     Serial.print("Intersection 1 - State: ");
     Serial.print(traffic_data->signal_states[0]);
     Serial.print(" | Vehicles: ");
     Serial.println(traffic_data->vehicle_count[0]);
     Serial.print("Intersection 2 - State: ");
     Serial.print(traffic_data->signal_states[1]);
     Serial.print(" | Vehicles: ");
     Serial.println(traffic_data->vehicle_count[1]);
     Serial.print("Total vehicles: ");
     Serial.println(traffic_data->total_vehicles);
     Serial.print("Green time I1: ");
     Serial.print(green_time_1);
     Serial.print("ms | I2: ");
     Serial.print(green_time_2);
     Serial.println("ms");
     Serial.println("-------------------");
 }
 
 /**
  * display_menu - shows serial interface menu
  */
 void display_menu(void)
 {
     Serial.println("\n=== MENU ===");
     Serial.println("1 - Show traffic status");
     Serial.println("2 - Toggle manual override");
     Serial.println("3 - Switch lights (manual mode)");
     Serial.println("4 - Reset vehicle counts");
     Serial.println("============");
 }
 
 /**
  * handle_serial_input - processes serial commands
  */
 void handle_serial_input(void)
 {
     if (Serial.available() > 0)
     {
         char cmd = Serial.read();
 
         if (cmd == '1')
         {
             log_traffic_data();
         }
         else if (cmd == '2')
         {
             manual_mode = !manual_mode;
             Serial.print("Manual mode: ");
             Serial.println(manual_mode ? "ON" : "OFF");
         }
         else if (cmd == '3' && manual_mode)
         {
             if (intersection1.state == 0)
             {
                 set_light(&intersection1, 1);
                 set_light(&intersection2, 0);
             }
             else
             {
                 set_light(&intersection1, 0);
                 set_light(&intersection2, 1);
             }
             Serial.println("Lights switched manually.");
         }
         else if (cmd == '4')
         {
             if (traffic_data != NULL)
             {
                 traffic_data->vehicle_count[0] = 0;
                 traffic_data->vehicle_count[1] = 0;
                 traffic_data->total_vehicles = 0;
                 Serial.println("Vehicle counts reset.");
             }
         }
 
         display_menu();
     }
 }