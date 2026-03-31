package appInterface;

import java.util.Scanner;

import DB.DBConnect;
import appServices.AppServices;

import java.sql.*;

public class MainLoop {
	private static Scanner scanner = new Scanner(System.in);

	public static void execute() {
		Connection con = null;
		AppServices appServices = null;

		try {
			con = DBConnect.getConnection();
			appServices = new AppServices(con, scanner);
		} catch (SQLException e) {
			System.err.println("Failed to connect to the database: " + e.getMessage());
			return;
		}

		while (true) {
			printPrompt();
			int choice;
			try {
				choice = scanner.nextInt();
			} catch (Exception e) {
				System.out.println("\nInvalid input. Please enter a number.");
				scanner.nextLine(); // Consume the invalid input
				continue;
			}
			scanner.nextLine(); // Consume newline

			/**
			 * When you add services, dont forget to update the prompt message in
			 * printPrompt().
			 */

			switch (choice) {
				case 1 -> {
					appServices.addUserReview();
				}
				case 2 -> {
					appServices.browseGameByGenres();
				}
				case 3 -> {
					appServices.purchaseGame();
				}
				case 4 -> {
					appServices.viewGameLibrary();
				}
				case 5 -> {
					appServices.depositFunds();
				}
				case 6 -> {
					DBConnect.closeConnection(con);
					System.out.println("Exiting the application. Goodbye!");
					scanner.close();
					return;
				}
				default -> System.out.println("Invalid choice. Please try again.");
			}
			System.out.println("----------------------------------------");
		}
	}

	public static void printPrompt() {
		System.out.print("""
				Vapor Online Game Distributor Main Menu:
					1. Add a user review on game
					2. Search games by genre
					3. Buy a game
					4. View a user's game library
					5. Deposit fund to your account
					6. Quit
				Please enter the number corresponding to your choice:""");
	}

	public static void printNotImplemented() {
		System.out.println("This feature is not implemented yet. Please choose another option.");
	}

}
