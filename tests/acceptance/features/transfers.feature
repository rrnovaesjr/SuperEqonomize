Feature: Moving money between my accounts

  Scenario: Move money to savings
    Given the household budget is open with EUR 250.00 in Checking and EUR 75.00 in Savings
    When I move EUR 50.00 to savings
    Then the Transfers view shows one transfer of "EUR 50.00" from "Checking" to "Savings"
    And the accounts view shows these balances:
      | Account  | Balance    |
      | Checking | EUR 200.00 |
      | Savings  | EUR 125.00 |
