#include "config.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const char *path = "test-config-roundtrip.tmp";
    Config config;
    Config loaded;
    char rtc_path[PATH_MAX];
    char flash_path[PATH_MAX];

    config_defaults(&config);
    assert(strcmp(config.machine_id, "omega-msx2") == 0);
    assert(config.model == MSX_MODEL_OMEGA_MSX2);
    assert(config.vdp_type == MSX_VDP_V9958);
    assert(config.memory_kb == 512);
    assert(!config.unified_rom_path[0]);
    assert(config.unified_rom_bank == 0);
    assert(!config.bios_path[0]);
    assert(!config.logo_path[0]);
    assert(!config.subrom_path[0]);
    assert(!config.disk_rom_path[0]);
    assert(!config.sunrise_rom_path[0]);
    assert(!config.msx_scsi);
    assert(!config.scsi_rom_path[0]);
    assert(!config.scsi_image_path[0]);
    assert(config.scsi_target_id == 0);
    assert(config.scsi_io_base == MSX_SCSI_DEFAULT_IO_BASE);
    assert(config.scsi_image_mode == ATA_IMAGE_READ_ONLY);
    assert(!config.sd_mapper);
    assert(!config.sd_mapper_rom_path[0]);
    assert(!config.megaflash);
    assert(!config.tcpip_unapi);
    assert(!config.cdx2);
    assert(!config.cdx2_rom_path[0]);
    assert(config.cdx2_rom_bank == 0);
    assert(!config.rdf600);
    assert(!config.rdf600_rom_path[0]);
    assert(!config.powergraph_v9990);
    assert(config.powergraph_video_source == MSX_VIDEO_SOURCE_AUTO);
    assert(!config.megaflash_rom_path[0]);
    assert(!config.megaflash_card_path[0][0]);
    assert(!config.megaflash_card_path[1][0]);
    assert(!config.sd_card_path[0][0]);
    assert(!config.sd_card_path[1][0]);
    assert(config.sd_mapper_ram);
    assert(!config.sd_mapper_alternate_driver);
    assert(config.sd_image_mode == SD_IMAGE_READ_ONLY);
    assert(!config.drive_a_path[0]);
    assert(!config.drive_b_path[0]);
    assert(config.floppy_image_mode == FLOPPY_IMAGE_READ_ONLY);
    assert(config.floppy.controller == MSX_FLOPPY_CONTROLLER_NONE);
    assert(config.floppy.primary_slot == -1);
    assert(config.floppy.secondary_slot == -1);
    assert(!config.ide_image_path[0]);
    assert(config.ide_image_mode == ATA_IMAGE_READ_ONLY);
    assert(!config.cassette_path[0]);
    assert(!config.cartridge_path[0][0]);
    assert(!config.cartridge_path[1][0]);
    assert(config.cartridge_mapper[0] == MSX_CART_MAPPER_AUTO);
    assert(config.cartridge_mapper[1] == MSX_CART_MAPPER_AUTO);
    assert(config.main_input == INPUT_PORT_A);
    assert(config.joy_port_device[0] == JOY_PORT_JOYSTICK);
    assert(config.joy_port_device[1] == JOY_PORT_JOYSTICK);
    assert(config.joystick_hidapi);
    assert(!config.extra_hardware);
    assert(config.rtc_persistence);
    assert(!config.cassette_audible_monitor);
    assert(!config.cassette_visual_monitor);
    assert(config.gif_width == GIF_CAPTURE_WIDTH_DEFAULT);
    assert(config.gif_fps == GIF_CAPTURE_FPS_DEFAULT);
    assert(!config.gif_ffmpeg);
    assert(config_cartridge_extension_count(&config) == 0);
    assert(config_cartridge_slot_available(&config, 0));
    assert(config_cartridge_slot_available(&config, 1));

    snprintf(config.path, sizeof(config.path), "%s", path);
    config.model = MSX_MODEL_PHILIPS_NMS8250;
    config.vdp_type = MSX_VDP_V9938;
    snprintf(config.machine_id, sizeof(config.machine_id),
             "my-nms8250");
    assert(config_rtc_path(
               &config, rtc_path, sizeof(rtc_path)) == 0);
    assert(strcmp(rtc_path, "./rtc/my-nms8250.cmos") == 0);
    config.megaflash = true;
    assert(config_megaflash_state_path(
               &config, flash_path, sizeof(flash_path)) == 0);
    assert(strcmp(
               flash_path,
               "./flash/megaflashrom-scc-plus-sd.flash") == 0);
    config.megaflash = false;
    snprintf(config.machine_id, sizeof(config.machine_id),
             "my nms/8250");
    assert(config_rtc_path(
               &config, rtc_path, sizeof(rtc_path)) == 0);
    assert(strcmp(rtc_path, "./rtc/my_nms_8250.cmos") == 0);
    snprintf(config.machine_id, sizeof(config.machine_id),
             "my-nms8250");
    config.rtc_persistence = false;
    assert(config_rtc_path(
               &config, rtc_path, sizeof(rtc_path)) == 0);
    assert(!rtc_path[0]);
    config.memory_kb = 4096;
    snprintf(config.bios_path, sizeof(config.bios_path),
             "/roms/nms8250_basic-bios2.rom");
    snprintf(config.logo_path, sizeof(config.logo_path),
             "/roms/cbios_logo.rom");
    snprintf(config.subrom_path, sizeof(config.subrom_path),
             "/roms/nms8250_msx2sub.rom");
    snprintf(config.disk_rom_path, sizeof(config.disk_rom_path),
             "/roms/nms8250_disk.rom");
    snprintf(config.cartridge_path[0],
             sizeof(config.cartridge_path[0]),
             "/roms/Metal Gear.rom");
    snprintf(config.cartridge_path[1],
             sizeof(config.cartridge_path[1]),
             "/roms/Arkanoid.rom");
    config.cartridge_mapper[0] = MSX_CART_MAPPER_KONAMI_SCC;
    config.cartridge_mapper[1] = MSX_CART_MAPPER_ASCII8;
    config.main_input = INPUT_PORT_B;
    config.joy_port_device[0] = JOY_PORT_MOUSE;
    config.joystick_hidapi = true;
    config.extra_hardware = true;
    config.sunrise_ide = true;
    snprintf(config.sunrise_rom_path,
             sizeof(config.sunrise_rom_path),
             "/roms/Nextor-2.1.1.SunriseIDE.ROM");
    snprintf(config.scsi_rom_path,
             sizeof(config.scsi_rom_path),
             "/roms/bert-scsi.rom");
    snprintf(config.scsi_image_path,
             sizeof(config.scsi_image_path),
             "/disks/MSXDOS2-SCSI.IMG");
    config.scsi_target_id = 3;
    config.scsi_io_base = MSX_SCSI_IO_BASE_30;
    config.scsi_image_mode = ATA_IMAGE_READ_WRITE;
    snprintf(config.cdx2_rom_path,
             sizeof(config.cdx2_rom_path),
             "/roms/cdx-2.rom");
    config.cdx2_rom_bank = 1;
    snprintf(config.rdf600_rom_path,
             sizeof(config.rdf600_rom_path),
             "/roms/RDF600_1_0.rom");
    snprintf(config.ide_image_path,
             sizeof(config.ide_image_path),
             "/disks/GBMSX.IMG");
    config.ide_image_mode = ATA_IMAGE_READ_WRITE;
    config.second_drive = true;
    snprintf(config.drive_a_path,
             sizeof(config.drive_a_path),
             "/disks/game-a.dsk");
    snprintf(config.drive_b_path,
             sizeof(config.drive_b_path),
             "/disks/game-b.dsk");
    config.floppy_image_mode = FLOPPY_IMAGE_READ_WRITE;
    snprintf(config.cassette_path,
             sizeof(config.cassette_path),
             "/tapes/software.cas");
    config.sd_mapper = true;
    config.tcpip_unapi = true;
    snprintf(config.sd_mapper_rom_path,
             sizeof(config.sd_mapper_rom_path),
             "/roms/SDXC110.ROM");
    snprintf(config.sd_card_path[0],
             sizeof(config.sd_card_path[0]),
             "/disks/NEXTOR-A.IMG");
    snprintf(config.sd_card_path[1],
             sizeof(config.sd_card_path[1]),
             "/disks/NEXTOR-B.IMG");
    snprintf(config.megaflash_rom_path,
             sizeof(config.megaflash_rom_path),
             "/roms/megaflashrom-scc-plus-sd.rom");
    snprintf(config.megaflash_card_path[0],
             sizeof(config.megaflash_card_path[0]),
             "/disks/MEGA-A.IMG");
    snprintf(config.megaflash_card_path[1],
             sizeof(config.megaflash_card_path[1]),
             "/disks/MEGA-B.IMG");
    config.sd_image_mode = SD_IMAGE_READ_WRITE;
    config.sd_mapper_ram = false;
    config.sd_mapper_alternate_driver = true;
    config.tinker = true;
    config.cassette_audible_monitor = true;
    config.cassette_visual_monitor = true;
    config.gif_width = 360;
    config.gif_fps = 10;
    config.gif_ffmpeg = true;
    assert(config_cartridge_extension_count(&config) == 2);
    assert(strcmp(config_cartridge_slot_owner(&config, 0),
                  "Sunrise IDE") == 0);
    assert(strcmp(config_cartridge_slot_owner(&config, 1),
                  "SD Mapper V2") == 0);
    assert(!config_cartridge_slot_available(&config, 0));
    assert(!config_cartridge_slot_available(&config, 1));
    for (int chooser = 0; chooser < CONFIG_FILE_CHOOSER_COUNT;
         ++chooser) {
        snprintf(config.file_chooser_dir[chooser], PATH_MAX,
                 "/chooser-history/%d", chooser);
    }
    assert(config_save(&config) == 0);

    config_load(&loaded, path);
    assert(loaded.model == MSX_MODEL_PHILIPS_NMS8250);
    assert(loaded.vdp_type == MSX_VDP_V9938);
    assert(strcmp(loaded.machine_id, "my-nms8250") == 0);
    assert(loaded.memory_kb == 4096);
    assert(loaded.extra_hardware);
    assert(loaded.sunrise_ide);
    assert(strcmp(loaded.sunrise_rom_path,
                  "/roms/Nextor-2.1.1.SunriseIDE.ROM") == 0);
    assert(!loaded.msx_scsi);
    assert(strcmp(loaded.scsi_rom_path,
                  "/roms/bert-scsi.rom") == 0);
    assert(strcmp(loaded.scsi_image_path,
                  "/disks/MSXDOS2-SCSI.IMG") == 0);
    assert(loaded.scsi_target_id == 3);
    assert(loaded.scsi_io_base == MSX_SCSI_IO_BASE_30);
    assert(loaded.scsi_image_mode == ATA_IMAGE_READ_WRITE);
    assert(strcmp(loaded.cdx2_rom_path,
                  "/roms/cdx-2.rom") == 0);
    assert(loaded.cdx2_rom_bank == 1);
    assert(strcmp(loaded.rdf600_rom_path,
                  "/roms/RDF600_1_0.rom") == 0);
    assert(strcmp(loaded.ide_image_path,
                  "/disks/GBMSX.IMG") == 0);
    assert(loaded.ide_image_mode == ATA_IMAGE_READ_WRITE);
    assert(loaded.second_drive);
    assert(!loaded.rtc_persistence);
    assert(strcmp(loaded.drive_a_path,
                  "/disks/game-a.dsk") == 0);
    assert(strcmp(loaded.drive_b_path,
                  "/disks/game-b.dsk") == 0);
    assert(loaded.floppy_image_mode ==
           FLOPPY_IMAGE_READ_WRITE);
    /* The controller comes from the selected machine catalogue entry,
     * rather than being duplicated in 1983.conf. */
    assert(loaded.floppy.controller == MSX_FLOPPY_CONTROLLER_NONE);
    assert(strcmp(loaded.cassette_path,
                  "/tapes/software.cas") == 0);
    assert(loaded.sd_mapper);
    assert(loaded.tcpip_unapi);
    assert(strcmp(loaded.sd_mapper_rom_path,
                  "/roms/SDXC110.ROM") == 0);
    assert(strcmp(loaded.sd_card_path[0],
                  "/disks/NEXTOR-A.IMG") == 0);
    assert(strcmp(loaded.sd_card_path[1],
                  "/disks/NEXTOR-B.IMG") == 0);
    assert(!loaded.megaflash);
    assert(strcmp(
               loaded.megaflash_rom_path,
               "/roms/megaflashrom-scc-plus-sd.rom") == 0);
    assert(strcmp(loaded.megaflash_card_path[0],
                  "/disks/MEGA-A.IMG") == 0);
    assert(strcmp(loaded.megaflash_card_path[1],
                  "/disks/MEGA-B.IMG") == 0);
    assert(loaded.sd_image_mode == SD_IMAGE_READ_WRITE);
    assert(!loaded.sd_mapper_ram);
    assert(loaded.sd_mapper_alternate_driver);
    assert(loaded.tinker);
    assert(loaded.joystick_hidapi);
    assert(loaded.cassette_audible_monitor);
    assert(loaded.cassette_visual_monitor);
    assert(loaded.gif_width == 360);
    assert(loaded.gif_fps == 10);
    assert(loaded.gif_ffmpeg);
    assert(strcmp(loaded.bios_path,
                  "/roms/nms8250_basic-bios2.rom") == 0);
    assert(strcmp(loaded.logo_path, "/roms/cbios_logo.rom") == 0);
    assert(strcmp(loaded.subrom_path,
                  "/roms/nms8250_msx2sub.rom") == 0);
    assert(strcmp(loaded.disk_rom_path,
                  "/roms/nms8250_disk.rom") == 0);
    assert(!loaded.unified_rom_path[0]);
    assert(loaded.unified_rom_bank == 0);
    assert(strcmp(loaded.cartridge_path[0],
                  "/roms/Metal Gear.rom") == 0);
    assert(strcmp(loaded.cartridge_path[1],
                  "/roms/Arkanoid.rom") == 0);
    assert(loaded.cartridge_mapper[0] ==
           MSX_CART_MAPPER_KONAMI_SCC);
    assert(loaded.cartridge_mapper[1] ==
           MSX_CART_MAPPER_ASCII8);
    assert(loaded.main_input == INPUT_PORT_B);
    assert(loaded.joy_port_device[0] == JOY_PORT_MOUSE);
    assert(loaded.joy_port_device[1] == JOY_PORT_JOYSTICK);
    for (int chooser = 0; chooser < CONFIG_FILE_CHOOSER_COUNT;
         ++chooser) {
        char expected[PATH_MAX];

        snprintf(expected, sizeof(expected),
                 "/chooser-history/%d", chooser);
        assert(strcmp(loaded.file_chooser_dir[chooser], expected) == 0);
    }

    {
        Config unified = loaded;

        snprintf(unified.unified_rom_path,
                 sizeof(unified.unified_rom_path),
                 "/roms/omega-unified.rom");
        unified.unified_rom_bank = 1;
        config_normalize(&unified);
        assert(!unified.bios_path[0]);
        assert(!unified.logo_path[0]);
        assert(!unified.subrom_path[0]);
        assert(!unified.disk_rom_path[0]);
    }

    {
        Config scsi_config = loaded;

        scsi_config.sunrise_ide = false;
        scsi_config.sd_mapper = false;
        scsi_config.megaflash = false;
        scsi_config.msx_scsi = true;
        config_normalize(&scsi_config);
        assert(config_cartridge_extension_count(&scsi_config) == 1);
        assert(strcmp(config_cartridge_slot_owner(&scsi_config, 0),
                      "MSX SCSI") == 0);
        scsi_config.cdx2 = true;
        scsi_config.scsi_io_base = MSX_SCSI_IO_BASE_D0;
        config_normalize(&scsi_config);
        assert(scsi_config.msx_scsi);
        assert(!scsi_config.cdx2);
        scsi_config.cdx2 = true;
        scsi_config.scsi_io_base = MSX_SCSI_IO_BASE_30;
        config_normalize(&scsi_config);
        assert(scsi_config.cdx2);
        assert(config_cartridge_extension_count(&scsi_config) == 2);
        scsi_config.scsi_target_id = 7;
        scsi_config.scsi_io_base = 0x80;
        config_normalize(&scsi_config);
        assert(scsi_config.scsi_target_id == 0);
        assert(scsi_config.scsi_io_base == MSX_SCSI_DEFAULT_IO_BASE);
    }

    {
        Config cdx_config = loaded;

        cdx_config.sunrise_ide = false;
        cdx_config.msx_scsi = false;
        cdx_config.sd_mapper = false;
        cdx_config.megaflash = false;
        cdx_config.cdx2 = true;
        snprintf(cdx_config.cdx2_rom_path,
                 sizeof(cdx_config.cdx2_rom_path),
                 "/roms/cdx-2.rom");
        config_normalize(&cdx_config);
        assert(config_cartridge_extension_count(&cdx_config) == 1);
        assert(strcmp(config_cartridge_slot_owner(&cdx_config, 0),
                      "CDX-2 FDC") == 0);
    }

    {
        Config rdf_config = loaded;

        rdf_config.sunrise_ide = false;
        rdf_config.sd_mapper = false;
        rdf_config.megaflash = false;
        rdf_config.cdx2 = false;
        rdf_config.rdf600 = true;
        config_normalize(&rdf_config);
        assert(config_cartridge_extension_count(&rdf_config) == 1);
        assert(strcmp(config_cartridge_slot_owner(&rdf_config, 0),
                      "RDF600 FDC") == 0);
    }

    {
        Config powergraph = loaded;

        powergraph.sunrise_ide = false;
        powergraph.sd_mapper = false;
        powergraph.megaflash = false;
        powergraph.cdx2 = false;
        powergraph.rdf600 = false;
        powergraph.powergraph_v9990 = true;
        powergraph.tinker = false;
        config_normalize(&powergraph);
        assert(powergraph.powergraph_v9990);
        assert(config_cartridge_extension_count(&powergraph) == 1);
        assert(strcmp(config_cartridge_slot_owner(&powergraph, 0),
                      "PowerGraph V9990") == 0);
        assert(!config_cartridge_slot_available(&powergraph, 0));
        assert(config_cartridge_slot_available(&powergraph, 1));
        assert(powergraph.powergraph_video_source == MSX_VIDEO_SOURCE_AUTO);
    }

    {
        Config picotron = loaded;
        char picotron_path[] = "/tmp/1983-picotron-config-test.conf";
        Config reloaded;

        picotron.sunrise_ide = true;
        picotron.sd_mapper = false;
        picotron.megaflash = false;
        picotron.cdx2 = false;
        picotron.rdf600 = false;
        picotron.powergraph_v9990 = false;
        picotron.rs232 = false;
        picotron.picotron = true;
        picotron.picotron_uart = 0x30;
        picotron.picotron_flow = 9;
        picotron.picotron_tcp_port = 70000;
        config_normalize(&picotron);
        assert(picotron.picotron);
        assert(picotron.picotron_uart == 0x80);
        assert(picotron.picotron_flow == 0);
        assert(picotron.picotron_tcp_port == 0);
        assert(config_cartridge_extension_count(&picotron) == 2);
        assert(strcmp(config_cartridge_slot_owner(&picotron, 1),
                      "PICOTRON MSX") == 0);

        /* The RS-232C interface owns 80h-87h, so the card moves to 20h.
         * With Sunrise IDE it also takes the second slot first. */
        picotron.rs232 = true;
        config_normalize(&picotron);
        assert(picotron.rs232 && !picotron.picotron);
        picotron.sunrise_ide = false;
        picotron.picotron = true;
        picotron.picotron_uart = 0x80;
        config_normalize(&picotron);
        assert(picotron.rs232 && picotron.picotron);
        assert(picotron.picotron_uart == 0x20);

        picotron.picotron_flow = 1;
        picotron.picotron_tcp_port = 2323;
        snprintf(picotron.path, sizeof(picotron.path), "%s",
                 picotron_path);
        assert(config_save(&picotron) == 0);
        config_load(&reloaded, picotron_path);
        assert(reloaded.picotron && reloaded.picotron_uart == 0x20);
        assert(reloaded.picotron_flow == 1);
        assert(reloaded.picotron_tcp_port == 2323);
        assert(remove(picotron_path) == 0);
    }

    loaded.scc = true;
    config_normalize(&loaded);
    assert(loaded.sunrise_ide);
    assert(loaded.sd_mapper);
    assert(!loaded.scc);
    loaded.sunrise_ide = false;
    loaded.megaflash = true;
    config_normalize(&loaded);
    assert(strcmp(config_cartridge_slot_owner(&loaded, 0),
                  "SD Mapper V2") == 0);
    assert(strcmp(config_cartridge_slot_owner(&loaded, 1),
                  "MegaFlashROM SCC+ SD") == 0);
    loaded.main_input = (InputPort)99;
    loaded.joy_port_device[0] = (JoyPortDevice)99;
    config_normalize(&loaded);
    assert(loaded.main_input == INPUT_PORT_A);
    assert(loaded.joy_port_device[0] == JOY_PORT_JOYSTICK);

    loaded.model = MSX_MODEL_GENERIC_MSX2;
    loaded.vdp_type = MSX_VDP_TMS9918;
    config_normalize(&loaded);
    assert(loaded.vdp_type == MSX_VDP_V9958);
    loaded.model = MSX_MODEL_GENERIC_MSX1;
    loaded.vdp_type = MSX_VDP_V9938;
    config_normalize(&loaded);
    assert(loaded.vdp_type == MSX_VDP_TMS9918);

    {
        FILE *powergraph = fopen(path, "w");

        assert(powergraph != NULL);
        assert(fputs("[extensions]\n"
                     "powergraph_v9990 = true\n"
                     "powergraph_video_source = v9990\n",
                     powergraph) >= 0);
        assert(fclose(powergraph) == 0);
        config_load(&loaded, path);
        assert(!loaded.tinker);
        assert(loaded.powergraph_v9990);
        assert(loaded.powergraph_video_source ==
               MSX_VIDEO_SOURCE_POWERGRAPH);
        assert(strcmp(config_cartridge_slot_owner(&loaded, 0),
                      "PowerGraph V9990") == 0);
    }

    /* A catalogue-defined controller can occupy either physical
     * cartridge port. The remaining port still accepts one extension. */
    loaded.sunrise_ide = true;
    loaded.sd_mapper = true;
    loaded.megaflash = true;
    loaded.floppy.controller =
        MSX_FLOPPY_CONTROLLER_PHILIPS_WD2793;
    loaded.floppy.primary_slot = 2;
    loaded.floppy.secondary_slot = -1;
    config_normalize(&loaded);
    assert(loaded.sunrise_ide);
    assert(!loaded.sd_mapper);
    assert(!loaded.megaflash);
    assert(config_cartridge_extension_count(&loaded) == 2);
    assert(strcmp(config_cartridge_slot_owner(&loaded, 0),
                  "Sunrise IDE") == 0);
    assert(strcmp(config_cartridge_slot_owner(&loaded, 1),
                  "Floppy controller") == 0);
    assert(!config_cartridge_slot_available(&loaded, 0));
    assert(!config_cartridge_slot_available(&loaded, 1));

    {
        FILE *legacy = fopen(path, "w");

        assert(legacy != NULL);
        assert(fputs("[media]\n"
                     "last_media_dir = /legacy-media\n"
                     "[file_chooser_history]\n"
                     "last_drive_a_dir = /floppy-images\n",
                     legacy) >= 0);
        assert(fclose(legacy) == 0);
        config_load(&loaded, path);
        for (int chooser = 0; chooser < CONFIG_FILE_CHOOSER_COUNT;
             ++chooser) {
            const char *expected =
                chooser == CONFIG_FILE_CHOOSER_DRIVE_A
                ? "/floppy-images" : "/legacy-media";

            assert(strcmp(loaded.file_chooser_dir[chooser],
                          expected) == 0);
        }
    }
    assert(remove(path) == 0);

    puts("configuration media tests passed");
    return 0;
}
