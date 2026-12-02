using Microsoft.EntityFrameworkCore.Migrations;

#nullable disable

namespace RfidAccess.Server.Data.Migrations
{
    /// <inheritdoc />
    public partial class OfflineEvents : Migration
    {
        /// <inheritdoc />
        protected override void Up(MigrationBuilder migrationBuilder)
        {
            migrationBuilder.AddColumn<string>(
                name: "DeviceBootId",
                table: "AccessEvents",
                type: "character varying(16)",
                maxLength: 16,
                nullable: true);

            migrationBuilder.AddColumn<long>(
                name: "DeviceEventId",
                table: "AccessEvents",
                type: "bigint",
                nullable: true);

            migrationBuilder.AddColumn<long>(
                name: "DeviceUptimeMs",
                table: "AccessEvents",
                type: "bigint",
                nullable: true);

            migrationBuilder.CreateIndex(
                name: "IX_AccessEvents_DeviceId_DeviceBootId_DeviceEventId",
                table: "AccessEvents",
                columns: new[] { "DeviceId", "DeviceBootId", "DeviceEventId" },
                unique: true,
                filter: "\"DeviceEventId\" IS NOT NULL");
        }

        /// <inheritdoc />
        protected override void Down(MigrationBuilder migrationBuilder)
        {
            migrationBuilder.DropIndex(
                name: "IX_AccessEvents_DeviceId_DeviceBootId_DeviceEventId",
                table: "AccessEvents");

            migrationBuilder.DropColumn(
                name: "DeviceBootId",
                table: "AccessEvents");

            migrationBuilder.DropColumn(
                name: "DeviceEventId",
                table: "AccessEvents");

            migrationBuilder.DropColumn(
                name: "DeviceUptimeMs",
                table: "AccessEvents");
        }
    }
}