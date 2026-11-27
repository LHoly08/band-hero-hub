const bytesToHex = @import("std").fmt.bytesToHex;

const InplaceVector = @import("InplaceVector.zig").InplaceVector;

const State = @import("Util.zig").State;

const USBHub = @import("USBHub.zig").USBHub;
const ConfigHub = @import("ConfigHub.zig").ConfigHub;

const zig_esp_error_check = @import("Util.zig").zig_esp_error_check;

const c = @cImport({
    @cInclude("freertos/FreeRTOS.h");
    @cInclude("freertos/task.h");
    @cInclude("nvs_flash.h");
    @cInclude("esp_mac.h");
    @cInclude("esp_netif.h");
    @cInclude("esp_event.h");
    @cInclude("stdio.h");
});

export fn app_main() void {
    zig_esp_error_check(c.nvs_flash_init());
    zig_esp_error_check(c.esp_netif_init());
    zig_esp_error_check(c.esp_event_loop_create_default());

    c.vTaskDelay(c.pdMS_TO_TICKS(1000));

    var state: State = .Configuring;
    var macs = InplaceVector([6]u8, 4).init();

    while (true) {
        switch (@atomicLoad(State, &state, .monotonic)) {
            State.Configuring => {
                var hub: ConfigHub = ConfigHub.init(&state, &macs);
                defer hub.deinit();

                hub.start();
                hub.loop();
            },
            State.WorkingUSB => {
                var hub: USBHub = USBHub.init(&state, &macs);
                defer hub.deinit();

                hub.start();
                hub.loop();
            },
        }
    }
}
