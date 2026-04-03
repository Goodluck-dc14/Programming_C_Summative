#!/bin/bash

# ============================================================
# Linux Server Health Monitoring and Alert Automation Script
# ============================================================

LOG_FILE="monitor_log.txt"
CPU_THRESHOLD=80
MEM_THRESHOLD=80
DISK_THRESHOLD=80
MONITOR_INTERVAL=60
MONITORING_PID=""

# ============================================================
# Utility Functions
# ============================================================

timestamp() {
    date "+%Y-%m-%d %H:%M:%S"
}

log_message() {
    local msg="$1"
    echo "[$(timestamp)] $msg" >> "$LOG_FILE"
}

print_separator() {
    echo "============================================"
}

# ============================================================
# Monitoring Functions
# ============================================================

get_cpu_usage() {
    local cpu_idle
    cpu_idle=$(top -bn1 | grep "Cpu(s)" | awk '{print $8}' | cut -d'.' -f1)
    if [ -z "$cpu_idle" ]; then
        cpu_idle=$(top -bn1 | grep "%Cpu" | awk '{print $8}' | cut -d'.' -f1)
    fi
    if [ -z "$cpu_idle" ]; then
        echo "N/A"
        return
    fi
    echo $((100 - cpu_idle))
}

get_memory_usage() {
    free | awk '/^Mem:/ {printf "%.0f", ($3/$2)*100}'
}

get_memory_details() {
    free -h | awk '/^Mem:/ {printf "Total: %s | Used: %s | Free: %s | Available: %s", $2, $3, $4, $7}'
}

get_disk_usage() {
    df -h / | awk 'NR==2 {print $5}' | tr -d '%'
}

get_disk_details() {
    df -h / | awk 'NR==2 {printf "Total: %s | Used: %s | Available: %s | Mount: %s", $2, $3, $4, $6}'
}

get_active_processes() {
    ps aux --no-headers | wc -l
}

get_top_processes() {
    echo "  PID    CPU%   MEM%   COMMAND"
    echo "  ----   ----   ----   -------"
    ps aux --sort=-%cpu | head -6 | tail -5 | awk '{printf "  %-6s %-6s %-6s %s\n", $2, $3, $4, $11}'
}

# ============================================================
# Display Functions
# ============================================================

display_system_health() {
    local cpu_usage mem_usage disk_usage proc_count

    cpu_usage=$(get_cpu_usage)
    mem_usage=$(get_memory_usage)
    disk_usage=$(get_disk_usage)
    proc_count=$(get_active_processes)

    print_separator
    echo "       SERVER HEALTH REPORT"
    echo "       $(timestamp)"
    print_separator

    echo ""
    echo "  CPU Usage:        ${cpu_usage}%"
    echo "  Memory Usage:     ${mem_usage}%"
    echo "  Memory Details:   $(get_memory_details)"
    echo "  Disk Usage (/):   ${disk_usage}%"
    echo "  Disk Details:     $(get_disk_details)"
    echo "  Active Processes: ${proc_count}"
    echo ""

    echo "  Top Processes by CPU:"
    get_top_processes
    echo ""
    print_separator

    log_message "Health check - CPU: ${cpu_usage}% | MEM: ${mem_usage}% | DISK: ${disk_usage}% | PROCS: ${proc_count}"

    check_thresholds "$cpu_usage" "$mem_usage" "$disk_usage"
}

# ============================================================
# Threshold and Alert Functions
# ============================================================

check_thresholds() {
    local cpu="$1"
    local mem="$2"
    local disk="$3"

    if [ "$cpu" != "N/A" ] && [ "$cpu" -ge "$CPU_THRESHOLD" ] 2>/dev/null; then
        echo "  *** ALERT: CPU usage (${cpu}%) exceeds threshold (${CPU_THRESHOLD}%) ***"
        log_message "ALERT: CPU usage ${cpu}% exceeds threshold ${CPU_THRESHOLD}%"
    fi

    if [ "$mem" -ge "$MEM_THRESHOLD" ] 2>/dev/null; then
        echo "  *** ALERT: Memory usage (${mem}%) exceeds threshold (${MEM_THRESHOLD}%) ***"
        log_message "ALERT: Memory usage ${mem}% exceeds threshold ${MEM_THRESHOLD}%"
    fi

    if [ "$disk" -ge "$DISK_THRESHOLD" ] 2>/dev/null; then
        echo "  *** ALERT: Disk usage (${disk}%) exceeds threshold (${DISK_THRESHOLD}%) ***"
        log_message "ALERT: Disk usage ${disk}% exceeds threshold ${DISK_THRESHOLD}%"
    fi
}

# ============================================================
# Configuration Functions
# ============================================================

configure_thresholds() {
    echo ""
    print_separator
    echo "  Current Thresholds:"
    echo "  CPU:    ${CPU_THRESHOLD}%"
    echo "  Memory: ${MEM_THRESHOLD}%"
    echo "  Disk:   ${DISK_THRESHOLD}%"
    print_separator
    echo ""

    read -p "  Enter new CPU threshold (1-100) [${CPU_THRESHOLD}]: " new_cpu
    if [ -n "$new_cpu" ]; then
        if [[ "$new_cpu" =~ ^[0-9]+$ ]] && [ "$new_cpu" -ge 1 ] && [ "$new_cpu" -le 100 ]; then
            CPU_THRESHOLD=$new_cpu
            echo "  CPU threshold set to ${CPU_THRESHOLD}%"
        else
            echo "  Error: Invalid value. Keeping current threshold."
        fi
    fi

    read -p "  Enter new Memory threshold (1-100) [${MEM_THRESHOLD}]: " new_mem
    if [ -n "$new_mem" ]; then
        if [[ "$new_mem" =~ ^[0-9]+$ ]] && [ "$new_mem" -ge 1 ] && [ "$new_mem" -le 100 ]; then
            MEM_THRESHOLD=$new_mem
            echo "  Memory threshold set to ${MEM_THRESHOLD}%"
        else
            echo "  Error: Invalid value. Keeping current threshold."
        fi
    fi

    read -p "  Enter new Disk threshold (1-100) [${DISK_THRESHOLD}]: " new_disk
    if [ -n "$new_disk" ]; then
        if [[ "$new_disk" =~ ^[0-9]+$ ]] && [ "$new_disk" -ge 1 ] && [ "$new_disk" -le 100 ]; then
            DISK_THRESHOLD=$new_disk
            echo "  Disk threshold set to ${DISK_THRESHOLD}%"
        else
            echo "  Error: Invalid value. Keeping current threshold."
        fi
    fi

    log_message "Thresholds updated - CPU: ${CPU_THRESHOLD}% | MEM: ${MEM_THRESHOLD}% | DISK: ${DISK_THRESHOLD}%"
    echo ""
    echo "  Thresholds updated successfully."
}

# ============================================================
# Log Functions
# ============================================================

view_logs() {
    echo ""
    print_separator
    echo "       ACTIVITY LOG"
    print_separator

    if [ -f "$LOG_FILE" ]; then
        tail -30 "$LOG_FILE"
    else
        echo "  No log file found."
    fi

    echo ""
    print_separator
}

clear_logs() {
    read -p "  Are you sure you want to clear all logs? (y/n): " confirm
    if [ "$confirm" = "y" ] || [ "$confirm" = "Y" ]; then
        > "$LOG_FILE"
        echo "  Logs cleared."
        log_message "Logs cleared by user."
    else
        echo "  Operation cancelled."
    fi
}

# ============================================================
# Continuous Monitoring
# ============================================================

start_monitoring() {
    if [ -n "$MONITORING_PID" ] && kill -0 "$MONITORING_PID" 2>/dev/null; then
        echo "  Monitoring is already running (PID: $MONITORING_PID)."
        return
    fi

    echo "  Starting continuous monitoring every ${MONITOR_INTERVAL} seconds..."
    echo "  Press any menu option to interact while monitoring runs."
    log_message "Continuous monitoring started (interval: ${MONITOR_INTERVAL}s)"

    (
        while true; do
            cpu_usage=$(get_cpu_usage)
            mem_usage=$(get_memory_usage)
            disk_usage=$(get_disk_usage)
            proc_count=$(get_active_processes)

            log_message "AUTO - CPU: ${cpu_usage}% | MEM: ${mem_usage}% | DISK: ${disk_usage}% | PROCS: ${proc_count}"
            check_thresholds "$cpu_usage" "$mem_usage" "$disk_usage" >> "$LOG_FILE"

            sleep "$MONITOR_INTERVAL"
        done
    ) &

    MONITORING_PID=$!
    echo "  Monitoring started with PID: $MONITORING_PID"
}

stop_monitoring() {
    if [ -n "$MONITORING_PID" ] && kill -0 "$MONITORING_PID" 2>/dev/null; then
        kill "$MONITORING_PID" 2>/dev/null
        wait "$MONITORING_PID" 2>/dev/null
        echo "  Monitoring stopped."
        log_message "Continuous monitoring stopped."
        MONITORING_PID=""
    else
        echo "  No active monitoring process."
    fi
}

# ============================================================
# Main Menu
# ============================================================

display_main_menu() {
    echo ""
    print_separator
    echo "   SERVER HEALTH MONITOR - MAIN MENU"
    print_separator
    echo "  1) Display current system health"
    echo "  2) Configure monitoring thresholds"
    echo "  3) View activity logs"
    echo "  4) Clear logs"
    echo "  5) Start continuous monitoring"
    echo "  6) Stop continuous monitoring"
    echo "  7) Exit"
    print_separator
    echo ""
}

main() {
    log_message "Server Health Monitor started."

    while true; do
        display_main_menu
        read -p "  Select option [1-7]: " choice

        case $choice in
            1) display_system_health ;;
            2) configure_thresholds ;;
            3) view_logs ;;
            4) clear_logs ;;
            5) start_monitoring ;;
            6) stop_monitoring ;;
            7)
                stop_monitoring
                log_message "Server Health Monitor exited."
                echo "  Goodbye!"
                exit 0
                ;;
            *)
                echo "  Error: Invalid option. Please select 1-7."
                ;;
        esac
    done
}

# Run
main