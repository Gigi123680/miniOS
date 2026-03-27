package appServices;

import java.sql.*;
import DB.DBConnect;
import java.util.Scanner;

public class appServices {
	Connection con;

	public appServices(Connection con) {
		this.con = con;
	}

	public void addUserReview() {
		Scanner scanner = new Scanner(System.in);
		System.out.print("Enter username: ");
		String username = scanner.nextLine();
		System.out.print("Enter game name: ");
		String gameName = scanner.nextLine();
		System.out.println("Enter review text (one line, max 1000 characters): ");
		String reviewText = scanner.nextLine();
	}

}
