using System;
using Microsoft.EntityFrameworkCore.Migrations;

#nullable disable

namespace RfidAccess.Server.Data.Migrations
{
    /// <inheritdoc />
    public partial class SnakeCaseAndRetention : Migration
    {
        /// <inheritdoc />
        protected override void Up(MigrationBuilder migrationBuilder)
        {
            migrationBuilder.DropForeignKey(
                name: "FK_AccessEvents_Cards_CardId",
                table: "AccessEvents");

            migrationBuilder.DropForeignKey(
                name: "FK_AccessEvents_Devices_DeviceId",
                table: "AccessEvents");

            migrationBuilder.DropForeignKey(
                name: "FK_AccessEvents_Users_UserId",
                table: "AccessEvents");

            migrationBuilder.DropForeignKey(
                name: "FK_Cards_Devices_DeviceId",
                table: "Cards");

            migrationBuilder.DropForeignKey(
                name: "FK_Cards_Users_UserId",
                table: "Cards");

            migrationBuilder.DropForeignKey(
                name: "FK_Commands_Devices_DeviceId",
                table: "Commands");

            migrationBuilder.DropPrimaryKey(
                name: "PK_Users",
                table: "Users");

            migrationBuilder.DropPrimaryKey(
                name: "PK_Devices",
                table: "Devices");

            migrationBuilder.DropPrimaryKey(
                name: "PK_Commands",
                table: "Commands");

            migrationBuilder.DropIndex(
                name: "IX_Commands_DeviceId_Type",
                table: "Commands");

            migrationBuilder.DropPrimaryKey(
                name: "PK_Cards",
                table: "Cards");

            migrationBuilder.DropPrimaryKey(
                name: "PK_AccessEvents",
                table: "AccessEvents");

            migrationBuilder.DropIndex(
                name: "IX_AccessEvents_DeviceId_DeviceBootId_DeviceEventId",
                table: "AccessEvents");

            migrationBuilder.RenameTable(
                name: "Users",
                newName: "users");

            migrationBuilder.RenameTable(
                name: "Devices",
                newName: "devices");

            migrationBuilder.RenameTable(
                name: "Commands",
                newName: "commands");

            migrationBuilder.RenameTable(
                name: "Cards",
                newName: "cards");

            migrationBuilder.RenameTable(
                name: "AccessEvents",
                newName: "access_events");

            migrationBuilder.RenameColumn(
                name: "Name",
                table: "users",
                newName: "name");

            migrationBuilder.RenameColumn(
                name: "Id",
                table: "users",
                newName: "id");

            migrationBuilder.RenameColumn(
                name: "IsActive",
                table: "users",
                newName: "is_active");

            migrationBuilder.RenameColumn(
                name: "Name",
                table: "devices",
                newName: "name");

            migrationBuilder.RenameColumn(
                name: "Id",
                table: "devices",
                newName: "id");

            migrationBuilder.RenameColumn(
                name: "PublicId",
                table: "devices",
                newName: "public_id");

            migrationBuilder.RenameColumn(
                name: "IsActive",
                table: "devices",
                newName: "is_active");

            migrationBuilder.RenameColumn(
                name: "ApiKeyHash",
                table: "devices",
                newName: "api_key_hash");

            migrationBuilder.RenameIndex(
                name: "IX_Devices_PublicId",
                table: "devices",
                newName: "ix_devices_public_id");

            migrationBuilder.RenameIndex(
                name: "IX_Devices_ApiKeyHash",
                table: "devices",
                newName: "ix_devices_api_key_hash");

            migrationBuilder.RenameColumn(
                name: "Type",
                table: "commands",
                newName: "type");

            migrationBuilder.RenameColumn(
                name: "Id",
                table: "commands",
                newName: "id");

            migrationBuilder.RenameColumn(
                name: "IssuedAtUtc",
                table: "commands",
                newName: "issued_at_utc");

            migrationBuilder.RenameColumn(
                name: "DurationMs",
                table: "commands",
                newName: "duration_ms");

            migrationBuilder.RenameColumn(
                name: "DeviceId",
                table: "commands",
                newName: "device_id");

            migrationBuilder.RenameColumn(
                name: "CreatedAtUtc",
                table: "commands",
                newName: "created_at_utc");

            migrationBuilder.RenameIndex(
                name: "IX_Commands_DeviceId_IssuedAtUtc",
                table: "commands",
                newName: "ix_commands_device_id_issued_at_utc");

            migrationBuilder.RenameColumn(
                name: "Uid",
                table: "cards",
                newName: "uid");

            migrationBuilder.RenameColumn(
                name: "Id",
                table: "cards",
                newName: "id");

            migrationBuilder.RenameColumn(
                name: "UserId",
                table: "cards",
                newName: "user_id");

            migrationBuilder.RenameColumn(
                name: "IsActive",
                table: "cards",
                newName: "is_active");

            migrationBuilder.RenameColumn(
                name: "DeviceId",
                table: "cards",
                newName: "device_id");

            migrationBuilder.RenameIndex(
                name: "IX_Cards_Uid",
                table: "cards",
                newName: "ix_cards_uid");

            migrationBuilder.RenameIndex(
                name: "IX_Cards_UserId",
                table: "cards",
                newName: "ix_cards_user_id");

            migrationBuilder.RenameIndex(
                name: "IX_Cards_DeviceId",
                table: "cards",
                newName: "ix_cards_device_id");

            migrationBuilder.RenameColumn(
                name: "Uid",
                table: "access_events",
                newName: "uid");

            migrationBuilder.RenameColumn(
                name: "Source",
                table: "access_events",
                newName: "source");

            migrationBuilder.RenameColumn(
                name: "Reason",
                table: "access_events",
                newName: "reason");

            migrationBuilder.RenameColumn(
                name: "Allowed",
                table: "access_events",
                newName: "allowed");

            migrationBuilder.RenameColumn(
                name: "Id",
                table: "access_events",
                newName: "id");

            migrationBuilder.RenameColumn(
                name: "UserId",
                table: "access_events",
                newName: "user_id");

            migrationBuilder.RenameColumn(
                name: "DeviceUptimeMs",
                table: "access_events",
                newName: "device_uptime_ms");

            migrationBuilder.RenameColumn(
                name: "DeviceId",
                table: "access_events",
                newName: "device_id");

            migrationBuilder.RenameColumn(
                name: "DeviceEventId",
                table: "access_events",
                newName: "device_event_id");

            migrationBuilder.RenameColumn(
                name: "DeviceBootId",
                table: "access_events",
                newName: "device_boot_id");

            migrationBuilder.RenameColumn(
                name: "CreatedAtUtc",
                table: "access_events",
                newName: "created_at_utc");

            migrationBuilder.RenameColumn(
                name: "CardId",
                table: "access_events",
                newName: "card_id");

            migrationBuilder.RenameIndex(
                name: "IX_AccessEvents_UserId",
                table: "access_events",
                newName: "ix_access_events_user_id");

            migrationBuilder.RenameIndex(
                name: "IX_AccessEvents_DeviceId_CreatedAtUtc",
                table: "access_events",
                newName: "ix_access_events_device_id_created_at_utc");

            migrationBuilder.RenameIndex(
                name: "IX_AccessEvents_CardId",
                table: "access_events",
                newName: "ix_access_events_card_id");

            migrationBuilder.AddColumn<DateTimeOffset>(
                name: "expires_at_utc",
                table: "commands",
                type: "timestamp with time zone",
                nullable: true);

            migrationBuilder.AddPrimaryKey(
                name: "pk_users",
                table: "users",
                column: "id");

            migrationBuilder.AddPrimaryKey(
                name: "pk_devices",
                table: "devices",
                column: "id");

            migrationBuilder.AddPrimaryKey(
                name: "pk_commands",
                table: "commands",
                column: "id");

            migrationBuilder.AddPrimaryKey(
                name: "pk_cards",
                table: "cards",
                column: "id");

            migrationBuilder.AddPrimaryKey(
                name: "pk_access_events",
                table: "access_events",
                column: "id");

            migrationBuilder.CreateIndex(
                name: "ix_commands_device_id_type",
                table: "commands",
                columns: new[] { "device_id", "type" },
                unique: true,
                filter: "\"issued_at_utc\" IS NULL AND \"type\" = 'open'");

            migrationBuilder.CreateIndex(
                name: "ix_commands_issued_at_utc",
                table: "commands",
                column: "issued_at_utc");

            migrationBuilder.CreateIndex(
                name: "ix_access_events_created_at_utc",
                table: "access_events",
                column: "created_at_utc");

            migrationBuilder.CreateIndex(
                name: "ix_access_events_device_id_device_boot_id_device_event_id",
                table: "access_events",
                columns: new[] { "device_id", "device_boot_id", "device_event_id" },
                unique: true,
                filter: "\"device_event_id\" IS NOT NULL");

            migrationBuilder.AddForeignKey(
                name: "fk_access_events_cards_card_id",
                table: "access_events",
                column: "card_id",
                principalTable: "cards",
                principalColumn: "id",
                onDelete: ReferentialAction.SetNull);

            migrationBuilder.AddForeignKey(
                name: "fk_access_events_devices_device_id",
                table: "access_events",
                column: "device_id",
                principalTable: "devices",
                principalColumn: "id",
                onDelete: ReferentialAction.Restrict);

            migrationBuilder.AddForeignKey(
                name: "fk_access_events_users_user_id",
                table: "access_events",
                column: "user_id",
                principalTable: "users",
                principalColumn: "id",
                onDelete: ReferentialAction.SetNull);

            migrationBuilder.AddForeignKey(
                name: "fk_cards_devices_device_id",
                table: "cards",
                column: "device_id",
                principalTable: "devices",
                principalColumn: "id",
                onDelete: ReferentialAction.Restrict);

            migrationBuilder.AddForeignKey(
                name: "fk_cards_users_user_id",
                table: "cards",
                column: "user_id",
                principalTable: "users",
                principalColumn: "id",
                onDelete: ReferentialAction.Restrict);

            migrationBuilder.AddForeignKey(
                name: "fk_commands_devices_device_id",
                table: "commands",
                column: "device_id",
                principalTable: "devices",
                principalColumn: "id",
                onDelete: ReferentialAction.Cascade);
        }

        /// <inheritdoc />
        protected override void Down(MigrationBuilder migrationBuilder)
        {
            migrationBuilder.DropForeignKey(
                name: "fk_access_events_cards_card_id",
                table: "access_events");

            migrationBuilder.DropForeignKey(
                name: "fk_access_events_devices_device_id",
                table: "access_events");

            migrationBuilder.DropForeignKey(
                name: "fk_access_events_users_user_id",
                table: "access_events");

            migrationBuilder.DropForeignKey(
                name: "fk_cards_devices_device_id",
                table: "cards");

            migrationBuilder.DropForeignKey(
                name: "fk_cards_users_user_id",
                table: "cards");

            migrationBuilder.DropForeignKey(
                name: "fk_commands_devices_device_id",
                table: "commands");

            migrationBuilder.DropPrimaryKey(
                name: "pk_users",
                table: "users");

            migrationBuilder.DropPrimaryKey(
                name: "pk_devices",
                table: "devices");

            migrationBuilder.DropPrimaryKey(
                name: "pk_commands",
                table: "commands");

            migrationBuilder.DropIndex(
                name: "ix_commands_device_id_type",
                table: "commands");

            migrationBuilder.DropIndex(
                name: "ix_commands_issued_at_utc",
                table: "commands");

            migrationBuilder.DropPrimaryKey(
                name: "pk_cards",
                table: "cards");

            migrationBuilder.DropPrimaryKey(
                name: "pk_access_events",
                table: "access_events");

            migrationBuilder.DropIndex(
                name: "ix_access_events_created_at_utc",
                table: "access_events");

            migrationBuilder.DropIndex(
                name: "ix_access_events_device_id_device_boot_id_device_event_id",
                table: "access_events");

            migrationBuilder.DropColumn(
                name: "expires_at_utc",
                table: "commands");

            migrationBuilder.RenameTable(
                name: "users",
                newName: "Users");

            migrationBuilder.RenameTable(
                name: "devices",
                newName: "Devices");

            migrationBuilder.RenameTable(
                name: "commands",
                newName: "Commands");

            migrationBuilder.RenameTable(
                name: "cards",
                newName: "Cards");

            migrationBuilder.RenameTable(
                name: "access_events",
                newName: "AccessEvents");

            migrationBuilder.RenameColumn(
                name: "name",
                table: "Users",
                newName: "Name");

            migrationBuilder.RenameColumn(
                name: "id",
                table: "Users",
                newName: "Id");

            migrationBuilder.RenameColumn(
                name: "is_active",
                table: "Users",
                newName: "IsActive");

            migrationBuilder.RenameColumn(
                name: "name",
                table: "Devices",
                newName: "Name");

            migrationBuilder.RenameColumn(
                name: "id",
                table: "Devices",
                newName: "Id");

            migrationBuilder.RenameColumn(
                name: "public_id",
                table: "Devices",
                newName: "PublicId");

            migrationBuilder.RenameColumn(
                name: "is_active",
                table: "Devices",
                newName: "IsActive");

            migrationBuilder.RenameColumn(
                name: "api_key_hash",
                table: "Devices",
                newName: "ApiKeyHash");

            migrationBuilder.RenameIndex(
                name: "ix_devices_public_id",
                table: "Devices",
                newName: "IX_Devices_PublicId");

            migrationBuilder.RenameIndex(
                name: "ix_devices_api_key_hash",
                table: "Devices",
                newName: "IX_Devices_ApiKeyHash");

            migrationBuilder.RenameColumn(
                name: "type",
                table: "Commands",
                newName: "Type");

            migrationBuilder.RenameColumn(
                name: "id",
                table: "Commands",
                newName: "Id");

            migrationBuilder.RenameColumn(
                name: "issued_at_utc",
                table: "Commands",
                newName: "IssuedAtUtc");

            migrationBuilder.RenameColumn(
                name: "duration_ms",
                table: "Commands",
                newName: "DurationMs");

            migrationBuilder.RenameColumn(
                name: "device_id",
                table: "Commands",
                newName: "DeviceId");

            migrationBuilder.RenameColumn(
                name: "created_at_utc",
                table: "Commands",
                newName: "CreatedAtUtc");

            migrationBuilder.RenameIndex(
                name: "ix_commands_device_id_issued_at_utc",
                table: "Commands",
                newName: "IX_Commands_DeviceId_IssuedAtUtc");

            migrationBuilder.RenameColumn(
                name: "uid",
                table: "Cards",
                newName: "Uid");

            migrationBuilder.RenameColumn(
                name: "id",
                table: "Cards",
                newName: "Id");

            migrationBuilder.RenameColumn(
                name: "user_id",
                table: "Cards",
                newName: "UserId");

            migrationBuilder.RenameColumn(
                name: "is_active",
                table: "Cards",
                newName: "IsActive");

            migrationBuilder.RenameColumn(
                name: "device_id",
                table: "Cards",
                newName: "DeviceId");

            migrationBuilder.RenameIndex(
                name: "ix_cards_uid",
                table: "Cards",
                newName: "IX_Cards_Uid");

            migrationBuilder.RenameIndex(
                name: "ix_cards_user_id",
                table: "Cards",
                newName: "IX_Cards_UserId");

            migrationBuilder.RenameIndex(
                name: "ix_cards_device_id",
                table: "Cards",
                newName: "IX_Cards_DeviceId");

            migrationBuilder.RenameColumn(
                name: "uid",
                table: "AccessEvents",
                newName: "Uid");

            migrationBuilder.RenameColumn(
                name: "source",
                table: "AccessEvents",
                newName: "Source");

            migrationBuilder.RenameColumn(
                name: "reason",
                table: "AccessEvents",
                newName: "Reason");

            migrationBuilder.RenameColumn(
                name: "allowed",
                table: "AccessEvents",
                newName: "Allowed");

            migrationBuilder.RenameColumn(
                name: "id",
                table: "AccessEvents",
                newName: "Id");

            migrationBuilder.RenameColumn(
                name: "user_id",
                table: "AccessEvents",
                newName: "UserId");

            migrationBuilder.RenameColumn(
                name: "device_uptime_ms",
                table: "AccessEvents",
                newName: "DeviceUptimeMs");

            migrationBuilder.RenameColumn(
                name: "device_id",
                table: "AccessEvents",
                newName: "DeviceId");

            migrationBuilder.RenameColumn(
                name: "device_event_id",
                table: "AccessEvents",
                newName: "DeviceEventId");

            migrationBuilder.RenameColumn(
                name: "device_boot_id",
                table: "AccessEvents",
                newName: "DeviceBootId");

            migrationBuilder.RenameColumn(
                name: "created_at_utc",
                table: "AccessEvents",
                newName: "CreatedAtUtc");

            migrationBuilder.RenameColumn(
                name: "card_id",
                table: "AccessEvents",
                newName: "CardId");

            migrationBuilder.RenameIndex(
                name: "ix_access_events_user_id",
                table: "AccessEvents",
                newName: "IX_AccessEvents_UserId");

            migrationBuilder.RenameIndex(
                name: "ix_access_events_device_id_created_at_utc",
                table: "AccessEvents",
                newName: "IX_AccessEvents_DeviceId_CreatedAtUtc");

            migrationBuilder.RenameIndex(
                name: "ix_access_events_card_id",
                table: "AccessEvents",
                newName: "IX_AccessEvents_CardId");

            migrationBuilder.AddPrimaryKey(
                name: "PK_Users",
                table: "Users",
                column: "Id");

            migrationBuilder.AddPrimaryKey(
                name: "PK_Devices",
                table: "Devices",
                column: "Id");

            migrationBuilder.AddPrimaryKey(
                name: "PK_Commands",
                table: "Commands",
                column: "Id");

            migrationBuilder.AddPrimaryKey(
                name: "PK_Cards",
                table: "Cards",
                column: "Id");

            migrationBuilder.AddPrimaryKey(
                name: "PK_AccessEvents",
                table: "AccessEvents",
                column: "Id");

            migrationBuilder.CreateIndex(
                name: "IX_Commands_DeviceId_Type",
                table: "Commands",
                columns: new[] { "DeviceId", "Type" },
                unique: true,
                filter: "\"IssuedAtUtc\" IS NULL AND \"Type\" = 'open'");

            migrationBuilder.CreateIndex(
                name: "IX_AccessEvents_DeviceId_DeviceBootId_DeviceEventId",
                table: "AccessEvents",
                columns: new[] { "DeviceId", "DeviceBootId", "DeviceEventId" },
                unique: true,
                filter: "\"DeviceEventId\" IS NOT NULL");

            migrationBuilder.AddForeignKey(
                name: "FK_AccessEvents_Cards_CardId",
                table: "AccessEvents",
                column: "CardId",
                principalTable: "Cards",
                principalColumn: "Id",
                onDelete: ReferentialAction.SetNull);

            migrationBuilder.AddForeignKey(
                name: "FK_AccessEvents_Devices_DeviceId",
                table: "AccessEvents",
                column: "DeviceId",
                principalTable: "Devices",
                principalColumn: "Id",
                onDelete: ReferentialAction.Restrict);

            migrationBuilder.AddForeignKey(
                name: "FK_AccessEvents_Users_UserId",
                table: "AccessEvents",
                column: "UserId",
                principalTable: "Users",
                principalColumn: "Id",
                onDelete: ReferentialAction.SetNull);

            migrationBuilder.AddForeignKey(
                name: "FK_Cards_Devices_DeviceId",
                table: "Cards",
                column: "DeviceId",
                principalTable: "Devices",
                principalColumn: "Id",
                onDelete: ReferentialAction.Restrict);

            migrationBuilder.AddForeignKey(
                name: "FK_Cards_Users_UserId",
                table: "Cards",
                column: "UserId",
                principalTable: "Users",
                principalColumn: "Id",
                onDelete: ReferentialAction.Restrict);

            migrationBuilder.AddForeignKey(
                name: "FK_Commands_Devices_DeviceId",
                table: "Commands",
                column: "DeviceId",
                principalTable: "Devices",
                principalColumn: "Id",
                onDelete: ReferentialAction.Cascade);
        }
    }
}
