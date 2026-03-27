package appInterface;

import java.util.Scanner;
import connection.DBConnect;
import java.sql.*;

public class MainLoop {
	private static Scanner scanner = new Scanner(System.in);

	public static void execute() {
		Connection con = null;

		try {
			con = DBConnect.getConnection();

			while (true) {
				printPrompt();
				int choice = scanner.nextInt();
				scanner.nextLine(); // Consume newline

				/**
				 * When you add services, dont forget to update the prompt message in
				 * printPrompt().
				 */

				switch (choice) {
					case 1 -> {
						printNotImplemented();
					}
					case 2 -> {
						printNotImplemented();
					}
					case 3 -> {
						printNotImplemented();
					}
					case 4 -> {
						printNotImplemented();
					}
					case 5 -> {
						printNotImplemented();
					}
					case 6 -> {
						DBConnect.closeConnection(con);
						System.out.println("Exiting the application. Goodbye!");
						return;
					}
					default -> System.out.println("Invalid choice. Please try again.");
				}
			}

		} catch (SQLException e) {
			e.printStackTrace();
		} finally {
			DBConnect.closeConnection(con);
		}
	}

	public static void printPrompt() {
		System.out.println("""
				Vapor Online Game Distributor Main Menu:
					1.
					2.
					3.
					4.
					5.
					6. Quit
				Please enter the number corresponding to your choice:
				""");
	}

	public static void printNotImplemented() {
		System.out.println("This feature is not implemented yet. Please choose another option.");
	}

}
